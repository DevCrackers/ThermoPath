// ThermoPath frontend: send the program to the server and show each stage.

const sourceBox = document.getElementById("source");
const outputBox = document.getElementById("output");
const errorBox = document.getElementById("errors");
const statusText = document.getElementById("status");
const tabsBar = document.getElementById("tabs");

let sections = {};

// Split compiler output into stages using the "===== NAME =====" headers
function splitSections(text) {
  const result = {};
  let current = null;

  for (const line of text.split("\n")) {
    const match = line.match(/^=+ (.+?) =+$/);
    if (match) {
      current = match[1];
      result[current] = [];
    } else if (current) {
      result[current].push(line);
    }
  }

  for (const name in result) {
    result[name] = result[name].join("\n").trim();
  }
  return result;
}

function showSection(name) {
  outputBox.textContent = sections[name];
  for (const button of tabsBar.children) {
    button.classList.toggle("active", button.textContent === name);
  }
}

function showResult(data) {
  sections = splitSections(data.stdout || "");
  tabsBar.innerHTML = "";

  for (const name of Object.keys(sections)) {
    const button = document.createElement("button");
    button.textContent = name;
    button.onclick = () => showSection(name);
    tabsBar.appendChild(button);
  }

  const names = Object.keys(sections);
  if (names.length > 0) {
    showSection(names[names.length - 1]); // last stage reached
  } else {
    outputBox.textContent = "";
  }

  const messages = (data.stderr || data.error || "").trim();
  errorBox.textContent = messages;
  errorBox.classList.toggle("hidden", messages === "");

  const ok = data.exitCode === 0;
  statusText.textContent = ok ? "Success" : "Errors found";
  statusText.className = ok ? "ok" : "fail";
}

async function compile() {
  statusText.textContent = "Compiling...";
  statusText.className = "";

  try {
    const response = await fetch("/compile", {
      method: "POST",
      body: sourceBox.value,
    });
    showResult(await response.json());
  } catch (err) {
    showResult({ error: "Could not reach the server: " + err.message });
  }
}

async function loadExample() {
  const response = await fetch("/example");
  sourceBox.value = await response.text();
}

document.getElementById("compile").onclick = compile;
document.getElementById("load-example").onclick = loadExample;

loadExample();
