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