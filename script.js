const DAG_VOLGORDE = [1, 2, 3, 4, 5, 6, 0];
const DAG_NAMEN = {
  1: "Mon",
  2: "Tue",
  3: "Wed",
  4: "Thu",
  5: "Fri",
  6: "Sat",
  0: "Sun"
};

let schedules = JSON.parse(localStorage.getItem("thermopad_schedules")) || [];

const lijstEl = document.getElementById("scheduleLijst");
const voegToeKnop = document.getElementById("voegToeKnop");
const dagKnoppen = document.querySelectorAll(".dag-knop");

dagKnoppen.forEach((knop) => {
  knop.addEventListener("click", () => {
    knop.classList.toggle("actief");
  });
});

function kiesPreset(type) {
  dagKnoppen.forEach((knop) => {
    const dag = parseInt(knop.dataset.dag, 10);
    if (type === "weekdays") {
      knop.classList.toggle("actief", dag >= 1 && dag <= 5);
    } else if (type === "weekend") {
      knop.classList.toggle("actief", dag === 0 || dag === 6);
    } else if (type === "everyday") {
      knop.classList.add("actief");
    }
  });
}

function getGeselecteerdeDagen() {
  const gekozen = [];
  dagKnoppen.forEach((knop) => {
    if (knop.classList.contains("actief")) {
      gekozen.push(parseInt(knop.dataset.dag, 10));
    }
  });
  return gekozen;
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
  localStorage.setItem("thermopad_schedules", JSON.stringify(schedules));
  tekenSchedules();

  const payload = schedules
    .map((s) => {
      const dagenStr = (s.days && s.days.length > 0) ? s.days.join("-") : "none";
      return `${s.start},${s.stop},${s.temp},${s.actief ? 1 : 0},${dagenStr}`;
    })
    .join(";");

  fetch("/schedules", {
    method: "POST",
    headers: { "Content-Type": "application/x-www-form-urlencoded" },
    body: "data=" + encodeURIComponent(payload)
  }).catch(() => {});
}

function tekenSchedules() {
  lijstEl.innerHTML = "";

  if (schedules.length === 0) {
    lijstEl.innerHTML = `<p class="geen-schedules">No schedules configured yet.</p>`;
    return;
  }

  schedules.forEach((item, index) => {
    const rij = document.createElement("div");
    rij.className = "schedule-item" + (item.actief ? "" : " uitgeschakeld");

    rij.innerHTML = `
      <div class="schedule-info">
        <span class="schedule-tijd">${item.start} → ${item.stop}</span>
        <div class="schedule-meta">
          <span class="schedule-temp">${item.temp} °C</span>
          <span>•</span>
          <span class="schedule-dagen">${formatteerDagen(item.days)}</span>
        </div>
      </div>
      <div class="schedule-acties">
        <label class="switch klein">
          <input type="checkbox" ${item.actief ? "checked" : ""} onchange="wisselSchedule(${index})">
          <span class="schuif"></span>
        </label>
        <button type="button" class="knop-verwijder" onclick="verwijderSchedule(${index})">✕</button>
      </div>
    `;

    lijstEl.appendChild(rij);
  });
}

voegToeKnop.addEventListener("click", () => {
  const start = document.getElementById("schedStart").value;
  const stop = document.getElementById("schedStop").value;
  let temp = parseInt(document.getElementById("schedTemp").value, 10);
  const days = getGeselecteerdeDagen();

  if (!start || !stop || isNaN(temp)) return;

  if (temp < 25) temp = 25;
  if (temp > 43) temp = 43;

  schedules.push({
    start: start,
    stop: stop,
    temp: temp,
    days: days,
    actief: true
  });

  slaSchedulesOp();
});

function wisselSchedule(index) {
  schedules[index].actief = !schedules[index].actief;
  slaSchedulesOp();
}

function verwijderSchedule(index) {
  schedules.splice(index, 1);
  slaSchedulesOp();
}

document.getElementById("aanUitSwitch").addEventListener("change", function () {
  const isAan = this.checked;
  document.getElementById("statusTekst").innerText = isAan ? "ON" : "OFF";
  fetch(`/set?aan=${isAan ? 1 : 0}`).catch(() => {});
});

document.getElementById("tempSlider").addEventListener("change", function () {
  fetch(`/set?temp=${this.value}`).catch(() => {});
});

function updateLokaleKlok() {
  const nu = new Date();
  const hh = String(nu.getHours()).padStart(2, "0");
  const mm = String(nu.getMinutes()).padStart(2, "0");
  document.getElementById("klokTijd").innerText = `${hh}:${mm}`;
}

function verversStatus() {
  fetch("/status")
    .then((res) => res.json())
    .then((data) => {
      document.getElementById("huidigeTemp").innerText = data.temp.toFixed(1) + " °C";
      document.getElementById("klokTijd").innerText = data.tijd;
      document.getElementById("aanUitSwitch").checked = data.aan;

      if (data.fout) {
        document.getElementById("statusTekst").innerText = "SAFETY OFF";
        const foutEl = document.getElementById("foutMelding");
        foutEl.innerText = data.fout;
        foutEl.hidden = false;
      } else {
        document.getElementById("foutMelding").hidden = true;
        if (!data.aan) {
          document.getElementById("statusTekst").innerText = "OFF";
        } else if (data.verwarmt) {
          document.getElementById("statusTekst").innerText = `HEATING (${data.doel}°C)`;
        } else {
          document.getElementById("statusTekst").innerText = `READY (${data.doel}°C)`;
        }
      }

      if (Array.isArray(data.schedules)) {
        schedules = data.schedules;
        localStorage.setItem("thermopad_schedules", JSON.stringify(schedules));
        tekenSchedules();
      }
    })
    .catch(() => {
      updateLokaleKlok();
    });
}

tekenSchedules();
updateLokaleKlok();
setInterval(verversStatus, 2000);
verversStatus();