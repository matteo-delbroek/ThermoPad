#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <time.h>
#include <math.h>
#include "secrets.h"

const int PIN_NTC = 34;
const int PIN_RELAIS = 26;

const float R_VAST = 10000.0;
const float R_NTC_25 = 10000.0;
const float BETA = 3950.0;
const float T_25 = 298.15;

const float MAX_VEILIG_TEMP = 51.0;
const float HYSTERESIS = 0.5;

struct Schedule {
  int startMin;
  int stopMin;
  int temp;
  bool actief;
  uint8_t dagenMask;
};

const int MAX_SCHEDULES = 10;
Schedule schedules[MAX_SCHEDULES];
int aantalSchedules = 0;

bool handmatigAan = false;
bool handmatigOverride = false;
int handmatigDoel = 38;
bool relaisStatus = false;
float huidigeTemp = 25.0;
String foutMelding = "";
String vorigeFoutMelding = "";
int laatsteActieveSchedule = -1;

WebServer server(80);
Preferences prefs;

int tijdNaarMinuten(String t) {
  int dubbelePunt = t.indexOf(':');
  if (dubbelePunt < 0) return -1;
  int uur = t.substring(0, dubbelePunt).toInt();
  int min = t.substring(dubbelePunt + 1).toInt();
  return uur * 60 + min;
}

String minutenNaarTijd(int m) {
  int uur = (m / 60) % 24;
  int min = m % 60;
  char buf[6];
  snprintf(buf, sizeof(buf), "%02d:%02d", uur, min);
  return String(buf);
}

uint8_t parseDagenMask(String dagenStr) {
  if (dagenStr == "none" || dagenStr.length() == 0) return 0;
  uint8_t mask = 0;
  int pos = 0;
  while (pos < dagenStr.length()) {
    int streep = dagenStr.indexOf('-', pos);
    String deel = (streep < 0) ? dagenStr.substring(pos) : dagenStr.substring(pos, streep);
    int dag = deel.toInt();
    if (dag >= 0 && dag <= 6) {
      mask |= (1 << dag);
    }
    if (streep < 0) break;
    pos = streep + 1;
  }
  return mask;
}

String formatDagenPayload(uint8_t mask) {
  if (mask == 0) return "none";
  String out = "";
  for (int d = 0; d <= 6; d++) {
    if (mask & (1 << d)) {
      if (out.length() > 0) out += "-";
      out += String(d);
    }
  }
  return out;
}

String serializeSchedules() {
  String out = "";
  for (int i = 0; i < aantalSchedules; i++) {
    if (i > 0) out += ";";
    out += minutenNaarTijd(schedules[i].startMin) + ",";
    out += minutenNaarTijd(schedules[i].stopMin) + ",";
    out += String(schedules[i].temp) + ",";
    out += schedules[i].actief ? "1," : "0,";
    out += formatDagenPayload(schedules[i].dagenMask);
  }
  return out;
}

void parseSchedules(String data) {
  aantalSchedules = 0;
  if (data.length() == 0) return;

  int startIdx = 0;
  while (startIdx < data.length() && aantalSchedules < MAX_SCHEDULES) {
    int puntKomma = data.indexOf(';', startIdx);
    String item = (puntKomma < 0) ? data.substring(startIdx) : data.substring(startIdx, puntKomma);

    int k1 = item.indexOf(',');
    int k2 = item.indexOf(',', k1 + 1);
    int k3 = item.indexOf(',', k2 + 1);
    int k4 = item.indexOf(',', k3 + 1);

    if (k1 > 0 && k2 > k1 && k3 > k2 && k4 > k3) {
      int sMin = tijdNaarMinuten(item.substring(0, k1));
      int eMin = tijdNaarMinuten(item.substring(k1 + 1, k2));
      int temp = constrain(item.substring(k2 + 1, k3).toInt(), 25, 50);
      bool act = item.substring(k3 + 1, k4).toInt() == 1;
      uint8_t mask = parseDagenMask(item.substring(k4 + 1));

      if (sMin >= 0 && eMin >= 0) {
        schedules[aantalSchedules++] = { sMin, eMin, temp, act, mask };
      }
    }

    if (puntKomma < 0) break;
    startIdx = puntKomma + 1;
  }
}

float leesTemperatuur() {
  long som = 0;
  for (int i = 0; i < 16; i++) {
    som += analogRead(PIN_NTC);
    delay(2);
  }
  float adc = som / 16.0;
  if (adc <= 20.0 || adc >= 4075.0) return -999.0;

  float rNtc = R_VAST * (adc / (4095.0 - adc));
  float steinhart = log(rNtc / R_NTC_25) / BETA + (1.0 / T_25);
  return (1.0 / steinhart) - 273.15;
}

bool isInTijdvak(int nu, int start, int stop) {
  if (start == stop) return false;
  if (start < stop) return (nu >= start && nu < stop);
  return (nu >= start || nu < stop);
}

bool magOpDagDraaien(uint8_t mask, int nuMin, int startMin, int stopMin, int wday) {
  if (mask == 0) return true;
  if (startMin < stopMin) {
    return (mask & (1 << wday)) != 0;
  }
  if (nuMin >= startMin) {
    return (mask & (1 << wday)) != 0;
  }
  int gisteren = (wday + 6) % 7;
  return (mask & (1 << gisteren)) != 0;
}

void zetRelais(bool aan) {
  if (relaisStatus != aan) {
    relaisStatus = aan;
    digitalWrite(PIN_RELAIS, relaisStatus ? HIGH : LOW);
    Serial.printf("[RELAIS] %s (Temp: %.1f C | Doel: %d C)\n", relaisStatus ? "AAN (verwarmen)" : "UIT", huidigeTemp, handmatigDoel);
  } else {
    digitalWrite(PIN_RELAIS, relaisStatus ? HIGH : LOW);
  }
}

void updateVerwarming() {
  huidigeTemp = leesTemperatuur();

  if (huidigeTemp < 0.0 || huidigeTemp > 65.0) {
    foutMelding = "Sensor fault detected";
    if (foutMelding != vorigeFoutMelding) {
      Serial.println("[VEILIGHEID] Sensorfout gedetecteerd! Verwarming uitgeschakeld.");
      vorigeFoutMelding = foutMelding;
    }
    zetRelais(false);
    return;
  }

  if (huidigeTemp >= MAX_VEILIG_TEMP) {
    foutMelding = "Overheat cutoff triggered";
    if (foutMelding != vorigeFoutMelding) {
      Serial.printf("[VEILIGHEID] Oververhitting (%.1f C >= %.1f C)! Noodstop geactiveerd.\n", huidigeTemp, MAX_VEILIG_TEMP);
      vorigeFoutMelding = foutMelding;
    }
    zetRelais(false);
    return;
  }

  if (vorigeFoutMelding != "") {
    Serial.println("[VEILIGHEID] Sensor weer normaal.");
    vorigeFoutMelding = "";
  }
  foutMelding = "";

  int actiefSchemaIndex = -1;
  struct tm tijdInfo;
  if (getLocalTime(&tijdInfo, 5)) {
    int nuMinuten = tijdInfo.tm_hour * 60 + tijdInfo.tm_min;
    int vandaag = tijdInfo.tm_wday;
    for (int i = 0; i < aantalSchedules; i++) {
      if (schedules[i].actief &&
          isInTijdvak(nuMinuten, schedules[i].startMin, schedules[i].stopMin) &&
          magOpDagDraaien(schedules[i].dagenMask, nuMinuten, schedules[i].startMin, schedules[i].stopMin, vandaag)) {
        actiefSchemaIndex = i;
        break;
      }
    }
  }

  if (actiefSchemaIndex != -1 && laatsteActieveSchedule != actiefSchemaIndex) {
    if (!handmatigOverride) {
      handmatigAan = true;
      handmatigDoel = schedules[actiefSchemaIndex].temp;
      Serial.printf("[SCHEDULE] Gestart (%s - %s) -> Doel: %d C\n",
                    minutenNaarTijd(schedules[actiefSchemaIndex].startMin).c_str(),
                    minutenNaarTijd(schedules[actiefSchemaIndex].stopMin).c_str(),
                    handmatigDoel);
    } else {
      Serial.printf("[SCHEDULE] Tijdvak (%s - %s) bereikt, maar handmatige AAN-stand blijft leidend tot eindtijd.\n",
                    minutenNaarTijd(schedules[actiefSchemaIndex].startMin).c_str(),
                    minutenNaarTijd(schedules[actiefSchemaIndex].stopMin).c_str());
    }
  } else if (actiefSchemaIndex == -1 && laatsteActieveSchedule != -1) {
    Serial.printf("[SCHEDULE] Eindtijd bereikt (%s) -> Verwarming UIT\n",
                  minutenNaarTijd(schedules[laatsteActieveSchedule].stopMin).c_str());
    handmatigAan = false;
    handmatigOverride = false;
    if (schedules[laatsteActieveSchedule].dagenMask == 0) {
      schedules[laatsteActieveSchedule].actief = false;
      prefs.putString("sched", serializeSchedules());
      Serial.println("[SCHEDULE] Eenmalig schedule automatisch uitgeschakeld.");
    }
  }
  laatsteActieveSchedule = actiefSchemaIndex;

  if (!handmatigAan) {
    zetRelais(false);
    return;
  }

  if (huidigeTemp < (handmatigDoel - HYSTERESIS)) {
    zetRelais(true);
  } else if (huidigeTemp >= handmatigDoel) {
    zetRelais(false);
  }
}

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ThermoPad</title>
  <style>
    :root {
      color-scheme: light dark;
      --papier: #e9ece6;
      --inkt: #1d2521;
      --zacht: #5c665f;
      --lijn: #c3c9bf;
      --veld: #f4f6f1;
      --warm: #b3361f;
    }

    @media (prefers-color-scheme: dark) {
      :root {
        --papier: #161a18;
        --inkt: #e7eae4;
        --zacht: #98a29a;
        --lijn: #343b37;
        --veld: #1e2321;
        --warm: #e2684c;
      }
    }

    * { box-sizing: border-box; margin: 0; padding: 0; }

    body {
      background: var(--papier);
      color: var(--inkt);
      font: 16px/1.45 system-ui, -apple-system, "Segoe UI", sans-serif;
      padding: 20px 18px 56px;
    }

    main { max-width: 420px; margin: 0 auto; }

    header {
      display: flex;
      justify-content: space-between;
      align-items: baseline;
      padding-bottom: 14px;
    }

    h1 { font-size: 1rem; font-weight: 600; }
    h2 { font-size: 1rem; font-weight: 600; }
    #klokTijd { color: var(--zacht); font-variant-numeric: tabular-nums; }

    section { border-top: 1px solid var(--lijn); padding: 22px 0; }

    .alleen-lezer {
      position: absolute;
      width: 1px; height: 1px;
      overflow: hidden;
      clip-path: inset(50%);
    }

    .zacht { color: var(--zacht); }

    .meting { display: flex; justify-content: space-between; align-items: center; gap: 16px; }

    .uitlezing {
      font-size: 4.75rem;
      font-weight: 300;
      line-height: 1;
      letter-spacing: -0.04em;
      font-variant-numeric: tabular-nums;
    }

    .eenheid { font-size: 1.5rem; letter-spacing: 0; color: var(--zacht); margin-left: 4px; }

    body[data-staat="verwarmt"] .uitlezing { color: var(--warm); }
    body[data-staat="uit"] .uitlezing,
    body[data-staat="offline"] .uitlezing { color: var(--zacht); }

    .status { margin-top: 10px; color: var(--zacht); }

    .fout-tekst { margin-top: 8px; color: var(--warm); font-weight: 600; font-size: 0.9rem; }

    .aanuit {
      min-width: 84px;
      height: 44px;
      border: 1.5px solid var(--inkt);
      border-radius: 4px;
      background: transparent;
      color: var(--inkt);
      font: inherit;
      font-weight: 600;
      cursor: pointer;
    }

    .aanuit[aria-checked="true"] { background: var(--inkt); color: var(--papier); }

    .rij-label { display: flex; justify-content: space-between; align-items: baseline; }
    .doel { font-size: 1.6rem; font-weight: 600; font-variant-numeric: tabular-nums; }

    input[type="range"] {
      -webkit-appearance: none;
      appearance: none;
      display: block;
      width: 100%;
      height: 48px;
      margin-top: 6px;
      background: transparent;
      cursor: pointer;
    }

    input[type="range"]::-webkit-slider-runnable-track {
      height: 48px;
      background: repeating-linear-gradient(to right, var(--zacht) 0 1px, transparent 1px calc(100% / 25)) left bottom / 100% 14px no-repeat;
      border-bottom: 1px solid var(--zacht);
    }

    input[type="range"]::-moz-range-track {
      height: 48px;
      background: repeating-linear-gradient(to right, var(--zacht) 0 1px, transparent 1px calc(100% / 25)) left bottom / 100% 14px no-repeat;
      border-bottom: 1px solid var(--zacht);
    }

    input[type="range"]::-webkit-slider-thumb {
      -webkit-appearance: none;
      width: 4px;
      height: 40px;
      margin-top: 4px;
      border: none;
      border-radius: 2px;
      background: var(--warm);
    }

    input[type="range"]::-moz-range-thumb {
      width: 4px;
      height: 40px;
      border: none;
      border-radius: 2px;
      background: var(--warm);
    }

    .schaal-labels {
      display: flex;
      justify-content: space-between;
      margin-top: 4px;
      font-size: 0.8rem;
      color: var(--zacht);
    }

    .tijd-rij { display: grid; grid-template-columns: 1fr 1fr 0.8fr; gap: 10px; margin-top: 14px; }
    .veld { display: flex; flex-direction: column; gap: 4px; }
    .veld label { font-size: 0.85rem; color: var(--zacht); }

    input[type="time"],
    input[type="number"] {
      width: 100%;
      padding: 10px 8px;
      border: 1px solid var(--lijn);
      border-radius: 4px;
      background: var(--veld);
      color: var(--inkt);
      font: inherit;
    }

    .herhaal { margin-top: 18px; }

    .herhaal-kop {
      display: flex;
      justify-content: space-between;
      align-items: baseline;
      flex-wrap: wrap;
      gap: 4px 12px;
      margin-bottom: 8px;
      font-size: 0.85rem;
    }

    .presets { display: flex; gap: 12px; }

    .preset {
      padding: 4px 0;
      border: none;
      background: none;
      color: var(--inkt);
      font: inherit;
      text-decoration: underline;
      cursor: pointer;
    }

    .dagen-rij { display: grid; grid-template-columns: repeat(7, 1fr); gap: 6px; }

    .dag {
      height: 40px;
      border: 1px solid var(--lijn);
      border-radius: 4px;
      background: var(--veld);
      color: var(--zacht);
      font: inherit;
      font-size: 0.85rem;
      cursor: pointer;
    }

    .dag[aria-pressed="true"] { background: var(--inkt); border-color: var(--inkt); color: var(--papier); }

    .primair {
      width: 100%;
      margin-top: 18px;
      padding: 12px;
      border: none;
      border-radius: 4px;
      background: var(--inkt);
      color: var(--papier);
      font: inherit;
      font-weight: 600;
      cursor: pointer;
    }

    .schedule-lijst { margin-top: 22px; }

    .schedule-item {
      display: flex;
      justify-content: space-between;
      align-items: center;
      gap: 12px;
      padding: 12px 0;
      border-top: 1px solid var(--lijn);
    }

    .schedule-item:last-child { border-bottom: 1px solid var(--lijn); }
    .schedule-item.uitgeschakeld .schedule-info { opacity: 0.5; }

    .schedule-tijd { display: block; font-size: 1.2rem; font-variant-numeric: tabular-nums; }
    .schedule-meta { display: block; font-size: 0.88rem; color: var(--zacht); }

    .schedule-acties { display: flex; align-items: center; gap: 16px; }
    .schedule-acties input { width: 22px; height: 22px; accent-color: var(--inkt); cursor: pointer; }

    .verwijder {
      border: none;
      background: none;
      color: var(--zacht);
      font: inherit;
      font-size: 0.88rem;
      text-decoration: underline;
      cursor: pointer;
    }

    .geen-schedules { color: var(--zacht); font-size: 0.9rem; }

    button:focus-visible,
    input:focus-visible { outline: 2px solid var(--warm); outline-offset: 2px; }

    @media (prefers-reduced-motion: reduce) {
      * { transition: none !important; }
    }
  </style>
</head>
<body data-staat="offline">
  <main>
    <header>
      <h1>ThermoPad</h1>
      <span id="klokTijd">--:--</span>
    </header>

    <section>
      <div class="meting">
        <div>
          <span class="alleen-lezer">Current temperature</span>
          <div class="uitlezing"><span id="huidigeTemp">--.-</span><span class="eenheid">°C</span></div>
        </div>
        <button type="button" id="aanUitKnop" class="aanuit" role="switch" aria-checked="false" aria-label="Heating">Off</button>
      </div>
      <p id="statusTekst" class="status" aria-live="polite">Connecting…</p>
      <p id="foutMelding" class="fout-tekst" role="alert" hidden></p>
    </section>

    <section>
      <div class="rij-label">
        <h2>Target temperature</h2>
        <p class="doel"><span id="doelTemp">38</span> °C</p>
      </div>
      <input type="range" id="tempSlider" min="25" max="50" step="1" value="38" aria-label="Target temperature">
      <div class="schaal-labels"><span>25</span><span>50</span></div>
    </section>

    <section>
      <h2>Schedules</h2>

      <div class="tijd-rij">
        <div class="veld">
          <label for="schedStart">Start</label>
          <input type="time" id="schedStart" value="21:15">
        </div>
        <div class="veld">
          <label for="schedStop">Stop</label>
          <input type="time" id="schedStop" value="22:00">
        </div>
        <div class="veld">
          <label for="schedTemp">Temp (°C)</label>
          <input type="number" id="schedTemp" min="25" max="50" value="38" inputmode="numeric">
        </div>
      </div>

      <div class="herhaal">
        <div class="herhaal-kop">
          <span>Repeat on <span class="zacht">(none = run once)</span></span>
          <span class="presets">
            <button type="button" class="preset" data-preset="weekdays">Weekdays</button>
            <button type="button" class="preset" data-preset="weekend">Weekend</button>
            <button type="button" class="preset" data-preset="everyday">Every day</button>
          </span>
        </div>
        <div class="dagen-rij" id="dagenSelector">
          <button type="button" class="dag" data-dag="1" aria-pressed="true">Mo</button>
          <button type="button" class="dag" data-dag="2" aria-pressed="true">Tu</button>
          <button type="button" class="dag" data-dag="3" aria-pressed="true">We</button>
          <button type="button" class="dag" data-dag="4" aria-pressed="true">Th</button>
          <button type="button" class="dag" data-dag="5" aria-pressed="true">Fr</button>
          <button type="button" class="dag" data-dag="6" aria-pressed="false">Sa</button>
          <button type="button" class="dag" data-dag="0" aria-pressed="false">Su</button>
        </div>
      </div>

      <p id="formFout" class="fout-tekst" role="alert" hidden></p>
      <button type="button" id="voegToeKnop" class="primair">Add schedule</button>

      <p id="lijstMelding" class="fout-tekst" role="alert" hidden></p>
      <div id="scheduleLijst" class="schedule-lijst"></div>
    </section>
  </main>

  <script>
    const DAG_VOLGORDE = [1, 2, 3, 4, 5, 6, 0];
    const DAG_NAMEN = { 1: "Mon", 2: "Tue", 3: "Wed", 4: "Thu", 5: "Fri", 6: "Sat", 0: "Sun" };
    const MIN_TEMP = 25;
    const MAX_TEMP = 50;
    const WACHT_NA_ACTIE = 3000;

    const el = (id) => document.getElementById(id);
    const lijstEl = el("scheduleLijst");
    const dagKnoppen = document.querySelectorAll(".dag");
    const schakelaar = el("aanUitKnop");
    const slider = el("tempSlider");

    let schedules = leesOpgeslagen();
    let bedieningTot = 0;
    let schedulesTot = 0;
    let sliderTimer;

    function leesOpgeslagen() {
      try {
        const lijst = JSON.parse(localStorage.getItem("thermopad_schedules"));
        return Array.isArray(lijst) ? lijst : [];
      } catch {
        return [];
      }
    }

    function bewaarLokaal() {
      try {
        localStorage.setItem("thermopad_schedules", JSON.stringify(schedules));
      } catch {}
    }

    function tekst(id, waarde) {
      el(id).textContent = waarde;
    }

    function melding(id, waarde) {
      const p = el(id);
      p.textContent = waarde || "";
      p.hidden = !waarde;
    }

    function timeout(ms) {
      return typeof AbortSignal !== "undefined" && AbortSignal.timeout ? AbortSignal.timeout(ms) : undefined;
    }

    dagKnoppen.forEach((knop) => {
      knop.addEventListener("click", () => {
        knop.setAttribute("aria-pressed", knop.getAttribute("aria-pressed") !== "true");
      });
    });

    document.querySelectorAll(".preset").forEach((knop) => {
      knop.addEventListener("click", () => {
        const soort = knop.dataset.preset;
        dagKnoppen.forEach((dagKnop) => {
          const dag = Number(dagKnop.dataset.dag);
          const aan =
            soort === "everyday" ||
            (soort === "weekdays" && dag >= 1 && dag <= 5) ||
            (soort === "weekend" && (dag === 0 || dag === 6));
          dagKnop.setAttribute("aria-pressed", aan);
        });
      });
    });

    function getGeselecteerdeDagen() {
      return [...dagKnoppen]
        .filter((knop) => knop.getAttribute("aria-pressed") === "true")
        .map((knop) => Number(knop.dataset.dag));
    }

    function formatteerDagen(dagen) {
      if (!dagen || dagen.length === 0) return "Once";
      if (dagen.length === 7) return "Every day";

      const gesorteerd = [...dagen].sort((a, b) => DAG_VOLGORDE.indexOf(a) - DAG_VOLGORDE.indexOf(b));
      const sleutel = gesorteerd.join(",");

      if (sleutel === "1,2,3,4,5") return "Weekdays";
      if (sleutel === "6,0") return "Weekend";

      return gesorteerd.map((d) => DAG_NAMEN[d]).join(", ");
    }

    function slaSchedulesOp() {
      bewaarLokaal();
      tekenSchedules();
      melding("lijstMelding", "");
      schedulesTot = Date.now() + WACHT_NA_ACTIE;

      const payload = schedules
        .map((s) => {
          const dagenStr = s.days && s.days.length > 0 ? s.days.join("-") : "none";
          return `${s.start},${s.stop},${s.temp},${s.actief ? 1 : 0},${dagenStr}`;
        })
        .join(";");

      fetch("/schedules", {
        method: "POST",
        headers: { "Content-Type": "application/x-www-form-urlencoded" },
        body: "data=" + encodeURIComponent(payload),
        signal: timeout(5000)
      })
        .then((res) => {
          if (!res.ok) throw new Error(res.status);
        })
        .catch(() => {
          schedulesTot = 0;
          melding("lijstMelding", "Couldn't reach ThermoPad. This change was not saved.");
        });
    }

    function tekenSchedules() {
      lijstEl.replaceChildren();

      if (schedules.length === 0) {
        const leeg = document.createElement("p");
        leeg.className = "geen-schedules";
        leeg.textContent = "No schedules yet. Choose a time and days above, then add one.";
        lijstEl.append(leeg);
        return;
      }

      schedules.forEach((item, index) => {
        const rij = document.createElement("div");
        rij.className = "schedule-item" + (item.actief ? "" : " uitgeschakeld");
        rij.dataset.index = index;

        const info = document.createElement("div");
        info.className = "schedule-info";
        const tijd = document.createElement("span");
        tijd.className = "schedule-tijd";
        tijd.textContent = `${item.start}–${item.stop}`;
        const meta = document.createElement("span");
        meta.className = "schedule-meta";
        meta.textContent = `${formatteerDagen(item.days)}, ${item.temp} °C`;
        info.append(tijd, meta);

        const acties = document.createElement("div");
        acties.className = "schedule-acties";
        const vink = document.createElement("input");
        vink.type = "checkbox";
        vink.checked = !!item.actief;
        vink.setAttribute("aria-label", `Schedule ${item.start} to ${item.stop} enabled`);
        const weg = document.createElement("button");
        weg.type = "button";
        weg.className = "verwijder";
        weg.textContent = "Remove";
        acties.append(vink, weg);

        rij.append(info, acties);
        lijstEl.append(rij);
      });
    }

    lijstEl.addEventListener("change", (e) => {
      const rij = e.target.closest(".schedule-item");
      if (!rij || e.target.type !== "checkbox") return;
      schedules[Number(rij.dataset.index)].actief = e.target.checked;
      slaSchedulesOp();
    });

    lijstEl.addEventListener("click", (e) => {
      const rij = e.target.closest(".schedule-item");
      if (!rij || !e.target.classList.contains("verwijder")) return;
      schedules.splice(Number(rij.dataset.index), 1);
      slaSchedulesOp();
    });

    el("voegToeKnop").addEventListener("click", () => {
      const start = el("schedStart").value;
      const stop = el("schedStop").value;
      let temp = parseInt(el("schedTemp").value, 10);

      if (!start || !stop || isNaN(temp)) {
        melding("formFout", "Fill in a start time, a stop time and a temperature.");
        return;
      }
      if (start === stop) {
        melding("formFout", "Start and stop can't be the same time.");
        return;
      }
      melding("formFout", "");

      temp = Math.min(MAX_TEMP, Math.max(MIN_TEMP, temp));
      el("schedTemp").value = temp;

      schedules.push({ start, stop, temp, days: getGeselecteerdeDagen(), actief: true });
      schedules.sort((a, b) => a.start.localeCompare(b.start));
      slaSchedulesOp();
    });

    ["schedStart", "schedStop", "schedTemp"].forEach((id) => {
      el(id).addEventListener("input", () => melding("formFout", ""));
    });

    function zetSchakelaar(aan) {
      schakelaar.setAttribute("aria-checked", aan);
      schakelaar.textContent = aan ? "On" : "Off";
    }

    function zetSlider(waarde) {
      slider.value = waarde;
      tekst("doelTemp", slider.value);
    }

    schakelaar.addEventListener("click", () => {
      const aan = schakelaar.getAttribute("aria-checked") !== "true";
      bedieningTot = Date.now() + WACHT_NA_ACTIE;
      zetSchakelaar(aan);
      tekst("statusTekst", aan ? "Switching on…" : "Off");
      document.body.dataset.staat = aan ? "klaar" : "uit";
      fetch(`/set?aan=${aan ? 1 : 0}`, { signal: timeout(5000) }).catch(() => {
        bedieningTot = 0;
      });
    });

    slider.addEventListener("input", () => {
      tekst("doelTemp", slider.value);
      bedieningTot = Date.now() + WACHT_NA_ACTIE;
      clearTimeout(sliderTimer);
      sliderTimer = setTimeout(() => {
        fetch(`/set?temp=${slider.value}`, { signal: timeout(5000) }).catch(() => {
          bedieningTot = 0;
        });
      }, 350);
    });

    function updateLokaleKlok() {
      const nu = new Date();
      const hh = String(nu.getHours()).padStart(2, "0");
      const mm = String(nu.getMinutes()).padStart(2, "0");
      tekst("klokTijd", `${hh}:${mm}`);
    }

    function toonStatus(data) {
      const temp = Number(data.temp);
      tekst("huidigeTemp", Number.isFinite(temp) ? temp.toFixed(1) : "--.-");
      if (data.tijd) tekst("klokTijd", data.tijd);

      if (data.fout) {
        document.body.dataset.staat = "fout";
        tekst("statusTekst", "Safety off");
        melding("foutMelding", data.fout);
      } else {
        melding("foutMelding", "");
      }

      if (Date.now() > bedieningTot) {
        zetSchakelaar(!!data.aan);
        if (data.doel != null) zetSlider(data.doel);

        if (!data.fout) {
          if (!data.aan) {
            document.body.dataset.staat = "uit";
            tekst("statusTekst", "Off");
          } else if (data.verwarmt) {
            document.body.dataset.staat = "verwarmt";
            tekst("statusTekst", `Heating to ${data.doel} °C`);
          } else {
            document.body.dataset.staat = "klaar";
            tekst("statusTekst", `Holding ${data.doel} °C`);
          }
        }
      }

      if (Array.isArray(data.schedules) && Date.now() > schedulesTot) {
        if (JSON.stringify(data.schedules) !== JSON.stringify(schedules)) {
          schedules = data.schedules;
          bewaarLokaal();
          tekenSchedules();
        }
      }
    }

    function toonOffline() {
      document.body.dataset.staat = "offline";
      tekst("huidigeTemp", "--.-");
      tekst("statusTekst", "Not connected. Check that you're on the ThermoPad network.");
      updateLokaleKlok();
    }

    async function verversStatus() {
      if (!document.hidden) {
        try {
          const res = await fetch("/status", { signal: timeout(3000) });
          if (!res.ok) throw new Error(res.status);
          toonStatus(await res.json());
        } catch {
          toonOffline();
        }
      }
      setTimeout(verversStatus, 2000);
    }

    tekenSchedules();
    updateLokaleKlok();
    verversStatus();
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleSet() {
  if (server.hasArg("aan")) {
    handmatigAan = server.arg("aan").toInt() == 1;
    handmatigOverride = handmatigAan;
    Serial.printf("[UI] Schakelaar gewijzigd -> %s (Override: %s)\n",
                  handmatigAan ? "AAN" : "UIT",
                  handmatigOverride ? "ACTIEF" : "UIT");
  }
  if (server.hasArg("temp")) {
    handmatigDoel = constrain(server.arg("temp").toInt(), 25, 50);
    Serial.printf("[UI] Doeltemperatuur aangepast -> %d C\n", handmatigDoel);
  }
  updateVerwarming();
  server.send(200, "text/plain", "OK");
}

void handleSchedules() {
  if (server.hasArg("data")) {
    parseSchedules(server.arg("data"));
    prefs.putString("sched", serializeSchedules());
    laatsteActieveSchedule = -1;
    Serial.printf("[UI] Schedules bijgewerkt (%d opgeslagen):\n", aantalSchedules);
    for (int i = 0; i < aantalSchedules; i++) {
      Serial.printf("   #%d: %s - %s | %d C | %s | dagen=%s\n",
                    i + 1,
                    minutenNaarTijd(schedules[i].startMin).c_str(),
                    minutenNaarTijd(schedules[i].stopMin).c_str(),
                    schedules[i].temp,
                    schedules[i].actief ? "Actief" : "Uit",
                    formatDagenPayload(schedules[i].dagenMask).c_str());
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleStatus() {
  String tijdStr = "--:--";
  struct tm tijdInfo;
  if (getLocalTime(&tijdInfo, 5)) {
    char buf[6];
    snprintf(buf, sizeof(buf), "%02d:%02d", tijdInfo.tm_hour, tijdInfo.tm_min);
    tijdStr = String(buf);
  }

  String json = "{";
  json += "\"temp\":" + String(huidigeTemp, 1) + ",";
  json += "\"tijd\":\"" + tijdStr + "\",";
  json += "\"aan\":" + String(handmatigAan ? "true" : "false") + ",";
  json += "\"verwarmt\":" + String(relaisStatus ? "true" : "false") + ",";
  json += "\"doel\":" + String(handmatigDoel) + ",";
  json += "\"fout\":\"" + foutMelding + "\",";
  json += "\"schedules\":[";

  for (int i = 0; i < aantalSchedules; i++) {
    if (i > 0) json += ",";
    json += "{";
    json += "\"start\":\"" + minutenNaarTijd(schedules[i].startMin) + "\",";
    json += "\"stop\":\"" + minutenNaarTijd(schedules[i].stopMin) + "\",";
    json += "\"temp\":" + String(schedules[i].temp) + ",";
    json += "\"actief\":" + String(schedules[i].actief ? "true" : "false") + ",";
    json += "\"days\":[";
    bool eersteDag = true;
    for (int d = 0; d <= 6; d++) {
      if (schedules[i].dagenMask & (1 << d)) {
        if (!eersteDag) json += ",";
        json += String(d);
        eersteDag = false;
      }
    }
    json += "]}";
  }

  json += "]}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== ThermoPad opstarten ===");

  pinMode(PIN_RELAIS, OUTPUT);
  digitalWrite(PIN_RELAIS, LOW);
  analogReadResolution(12);

  prefs.begin("thermopad", false);
  parseSchedules(prefs.getString("sched", ""));
  Serial.printf("[OPSTART] %d schedule(s) geladen uit geheugen.\n", aantalSchedules);

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.printf("[WIFI] Hotspot gestart: %s (IP: %s)\n", AP_SSID, WiFi.softAPIP().toString().c_str());

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("[WIFI] Verbinden met %s", WIFI_SSID);

  unsigned long startPoging = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startPoging < 10000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[WIFI] Verbonden! Lokaal IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("[WIFI] Thuisnetwerk niet bereikt, alleen bereikbaar via hotspot.");
  }

  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.nist.gov");
  if (MDNS.begin("thermopad")) {
    Serial.println("[MDNS] Bereikbaar op http://thermopad.local");
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/set", HTTP_GET, handleSet);
  server.on("/schedules", HTTP_POST, handleSchedules);
  server.on("/status", HTTP_GET, handleStatus);
  server.begin();
  Serial.println("[SERVER] Webserver actief en klaar voor gebruik.");
}

void loop() {
  server.handleClient();
  updateVerwarming();
  delay(100);
}
