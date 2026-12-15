const $ = (id) => document.getElementById(id);

const conditions = {
  safe: {
    label: "Safe",
    status: "SAFE",
    title: "System is in safe state",
    text: "No warning has been triggered. This is a sample simulation.",
    alertHeading: "All clear",
    alertMessage: "The simulated system has not detected a warning.",
    indicator: "GREEN",
    action: "Continue monitoring",
    alertType: "No alert",
    symbol: "✓",
    resultClass: "safe-result",
    badge: "badge-safe",
    colorClass: "text-safe"
  },
  warning: {
    label: "Warning",
    status: "WARNING",
    title: "Warning condition reported",
    text: "A possible risk was selected. Review the situation and take appropriate safety precautions.",
    alertHeading: "Warning alert",
    alertMessage: "A simulated warning condition has been selected.",
    indicator: "AMBER",
    action: "Check the reported condition",
    alertType: "Warning",
    symbol: "!",
    resultClass: "warning-result",
    badge: "badge-warning",
    colorClass: "text-warning"
  },
  critical: {
    label: "Critical",
    status: "CRITICAL",
    title: "Critical condition reported",
    text: "A critical sample condition was selected. Treat this as a high-priority demonstration alert.",
    alertHeading: "Critical alert",
    alertMessage: "A simulated critical condition has been selected.",
    indicator: "RED",
    action: "Prioritise safety; seek help",
    alertType: "Critical",
    symbol: "!",
    resultClass: "critical-result",
    badge: "badge-critical",
    colorClass: "text-critical"
  }
};

let warningEvents = 0;
let activity = [];

function updateDashboard(key) {
  const data = conditions[key];
  const now = new Date();
  const time = now.toLocaleTimeString([], { hour: "2-digit", minute: "2-digit", second: "2-digit" });

  $("statusMetric").textContent = data.status;
  $("statusMetric").style.color = key === "safe" ? "var(--green)" : key === "warning" ? "var(--orange)" : "var(--red)";
  $("statusDescription").textContent = key === "safe" ? "No warning reported in this simulation." : "A " + data.label.toLowerCase() + " condition was selected.";
  $("resultBox").className = "result-box " + data.resultClass;
  $("resultSymbol").textContent = data.symbol;
  $("resultTitle").textContent = data.title;
  $("resultText").textContent = data.text;
  $("alertHeading").textContent = data.alertHeading;
  $("alertMessage").textContent = data.alertMessage;
  $("indicatorText").textContent = data.indicator;
  $("indicatorText").className = data.colorClass;
  $("actionText").textContent = data.action;
  $("alertType").textContent = data.alertType;

  const ring = document.querySelector(".alert-ring");
  ring.textContent = data.symbol;
  ring.style.background = key === "safe" ? "#eaf7f0" : key === "warning" ? "#fff4e4" : "#fff0f0";
  ring.style.color = key === "safe" ? "var(--green)" : key === "warning" ? "var(--orange)" : "var(--red)";

  if (key !== "safe") warningEvents++;
  $("warningCount").textContent = warningEvents;
  $("lastUpdated").textContent = time;

  activity.unshift({ time, condition: data.label, response: data.action, resultClass: data.badge });
  renderActivity();
}

function renderActivity() {
  const body = $("activityBody");
  if (!activity.length) {
    body.innerHTML = '<tr class="empty-row"><td colspan="4">No activity yet. Run a simulation to create a record.</td></tr>';
    return;
  }
  body.innerHTML = activity.map(item => `
    <tr>
      <td>${item.time}</td>
      <td>${item.condition}</td>
      <td>${item.response}</td>
      <td><span class="status-badge ${item.resultClass}">${item.condition.toUpperCase()}</span></td>
    </tr>`).join("");
}

$("runSimulation").addEventListener("click", () => {
  const selected = document.querySelector('input[name="condition"]:checked');
  if (selected) updateDashboard(selected.value);
});

$("clearLog").addEventListener("click", () => {
  activity = [];
  warningEvents = 0;
  $("warningCount").textContent = "0";
  renderActivity();
});

$("menuBtn").addEventListener("click", () => $("sidebar").classList.toggle("open"));
document.querySelectorAll(".nav-link").forEach(link => {
  link.addEventListener("click", () => $("sidebar").classList.remove("open"));
});

$("todayDate").textContent = new Date().toLocaleDateString([], { weekday: "short", month: "short", day: "numeric", year: "numeric" });
$("year").textContent = new Date().getFullYear();
