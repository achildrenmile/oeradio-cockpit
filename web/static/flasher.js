// Channel switch and the version shown next to the button.
const releases = "https://github.com/achildrenmile/oeradio-cockpit/releases";
const beta = document.getElementById("beta");
const button = document.getElementById("button");
const text = document.getElementById("version");
const notes = document.getElementById("notes");

let versions = {};
try {
  const answer = await fetch("versions.json", { cache: "no-store" });
  if (answer.ok) versions = await answer.json();
} catch {
  // handled below: no version, no button
}

function show() {
  const channel = beta.checked || !versions.stable ? "beta" : "stable";
  const version = versions[channel];
  button.hidden = !version;
  if (!version) {
    text.textContent = "Noch keine Version veröffentlicht.";
    return;
  }
  text.textContent = `Version ${version}${channel === "beta" ? " (Beta)" : ""}`;
  button.setAttribute("manifest", `manifest-${channel}.json`);
  notes.href = `${releases}/tag/firmware-v${version}`;
}

beta.addEventListener("change", show);
show();
