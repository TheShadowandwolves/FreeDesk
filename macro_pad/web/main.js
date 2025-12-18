const displaysEl = document.getElementById('displays');
const logEl = document.getElementById('log');
const selectedEl = document.getElementById('selected');
const dispText = document.getElementById('dispText');
const sendDisp = document.getElementById('sendDisp');
const removeDisplayBtn = document.getElementById('removeDisplay');
const addDisplayBtn = document.getElementById('addMoreDisplay');
const keybindsEl = document.getElementById('keybinds');
const removeKeybindsBtn = document.getElementById('removeKeyBinds');
const addKeybindsBtn = document.getElementById('addMoreKeyBinds');

let selected = null;

const API = "http://127.0.0.1:8000";

const imgFolder = './images/upload/';
const keybindFolder = './keybinds/';

// function to add displays
function addDisplay(id) {
  const dispDiv = document.createElement('div');
  dispDiv.className = 'displayTemplate';
  dispDiv.id = `d${id}`;
    dispDiv.innerHTML = `<h2 class="dispTitle">Display #${id}
    </h2><img id="dispImage" class="dispImage" src="" alt="Display Image" />
    <div id="addImage" class="addImage">
    <input class="imageInput" type="file" id="imageInput${id}" accept="image/*" />
    <button id="uploadImage${id}">Upload Image</button></div>`;
  displaysEl.appendChild(dispDiv);
}

function addMoreDisplay() {
    const newId = displaysEl.children.length;
    addDisplay(newId);
}

function updateDisplays() {
    // Update all display images from the server
    const displayCount = displaysEl.children.length;
    for (let i = 0; i < displayCount; i++) {
        const imgEl = document.querySelector(`#d${i} .dispImage`);
        if (!imgEl) continue;
        
        const imagePath = imgFolder + `display_${i}.png`;
        const img = new Image();
        img.onload = () => {
            imgEl.src = imagePath;
        };
        img.onerror = () => {
            imgEl.src = 'https://placehold.co/600x400';
        };
        img.src = imagePath;
    }
}

// Add 8 displays for example
for (let i = 0; i < 8; i++) {
  addDisplay(i);
  
}
updateDisplays();

// keybinds section would be similar
function addKeybind(id) {
  const keyDiv = document.createElement('div');
  keyDiv.className = 'keybindTemplate';
  keyDiv.id = `k${id}`;
  keyDiv.innerHTML = `<h2 class="keyTitle">Keybind #${id}</h2>
                      <div id="keyContent${id}" class="keyContent">Keybind content</div>
                      <input id="keyType${id}" type="text" class="keyType" placeholder="Enter keybind type (open/launch/cmd)" />
                      <input id="keyInput${id}" type="text" class="keyInput" placeholder="Enter keybind action" />
                      <input id="keyRepeat${id}" type="checkbox" class="keyRepeat" /> Repeat
                      <input id="keyDelay${id}" type="number" class="keyDelay" placeholder="Delay (ms)" />
                      <button id="setKeybindBtn${id}" class="setKeybindBtn">Set Keybind</button>
                      `;
  keybindsEl.appendChild(keyDiv);
}

function addMoreKeybind() {
    const newId = keybindsEl.children.length;
    addKeybind(newId);
}

function updateKeybinds() {
    const keybindCount = keybindsEl.children.length;

    for (let i = 0; i < keybindCount; i++) {
        const keyInputEl = document.getElementById(`keyContent${i}`);
        if (!keyInputEl) continue;

        fetch(`${API}/keybinds/keybind_${i}.json`)
            .then(r => {
                if (!r.ok) throw new Error("Failed to fetch keybind");
                return r.json();
            })
            .then(data => {
                // data = { action: "d" }
                keyInputEl.textContent = "Action: " + (data.action || "No action set");
            })
            .catch(err => {
                console.error(`Keybind ${i} error:`, err);
                keyInputEl.textContent = "";
            });
    }
}


// example: add 8 keybinds
for (let i = 0; i < 8; i++) {
  addKeybind(i);
}








function addLog(msg) {
  const p = document.createElement('div');
  p.textContent = `[${new Date().toLocaleTimeString()}] ${msg}`;
  logEl.prepend(p);
}
const API_HOST = "127.0.0.1:8000";
const ws = new WebSocket(`ws://${API_HOST}/ws`);

ws.onopen = () => addLog('Connected to server');
ws.onclose = () => addLog('Disconnected');
ws.onmessage = (ev) => {
  try {
    const data = JSON.parse(ev.data);
    if (data.type === 'input') {
      addLog(`${data.device} ${data.event} ${data.value ?? ''}`);
    }
    if (data.type === 'display') {
      // update preview
      const id = data.display_id; // e.g., d0
      const el = document.getElementById(id);
      if (el) el.querySelector('.content').textContent = data.content;
    }
  } catch (e) {
    addLog('Invalid JSON from server: ' + ev.data);
  }
}

sendDisp.addEventListener('click', () => {
  if (selected === null) {
    alert('Select a display preview first');
    return;
  }
  const content = dispText.value || '';
  const msg = { type: 'display', display_id: `d${selected}`, content };
  ws.send(JSON.stringify(msg));
  addLog(`Sent display d${selected} -> "${content}"`);
});





addDisplayBtn.addEventListener('click', () => {
  addMoreDisplay();
});

removeDisplayBtn.addEventListener('click', () => {
    if (selected === null) {
        alert('Select a display preview first');
        return;
    }
    const dispDiv = document.getElementById(`d${selected}`);
    displaysEl.removeChild(dispDiv);
    selected = null;
    selectedEl.textContent = 'None';
});

addKeybindsBtn.addEventListener('click', () => {
  addMoreKeybind();
}
);

removeKeybindsBtn.addEventListener('click', () => {
    if (selected === null) {
        alert('Select a keybind first');
        return;
    }
    const keyDiv = document.getElementById(`k${selected}`);
    keybindsEl.removeChild(keyDiv);
    selected = null;
    selectedEl.textContent = 'None';
});




// Event delegation for display selection and image upload
displaysEl.addEventListener('click', (event) => {
    const displayDiv = event.target.closest('.displayTemplate');
    if (!displayDiv || displayDiv.id === 'moreDisplay') return;
    const id = parseInt(displayDiv.id.substring(1));
    selected = id;
    selectedEl.textContent = `#${id}`;
    // Highlight selected display
    document.querySelectorAll('.displayTemplate').forEach(div => {
        div.style.border = div.id === `d${id}` ? '2px solid blue' : '1px solid #ccc';
    });
});

// Event delegation for image upload buttons
displaysEl.addEventListener('click', (event) => {
    // Check if an upload button was clicked
    // Get the imaged uploaded
    // Save the image into a save image folder
    // Update the display preview with the uploaded image
    if (event.target.tagName === 'BUTTON' && event.target.id.startsWith('uploadImage')) {
        const id = event.target.id.replace('uploadImage', '');
        const inputEl = document.getElementById(`imageInput${id}`);
        const file = inputEl.files[0];
        if (file) {
            const reader = new FileReader();
            reader.onload = function(e) {
                const imgEl = document.querySelector(`#d${id} .dispImage`);
                imgEl.src = e.target.result;
                addLog(`Uploaded image for display #${id}`);
            };
            reader.readAsDataURL(file);
            // write the uploaded image to the server to the /images/upload/ folder
            const formData = new FormData();
            formData.append('image', file);



            fetch(`${API}/api/images/upload/${id}`, {
            method: "POST",
            body: formData
            })
            .then(r => r.json())
            .then(data => {
            document.querySelector(`#d${id} .dispImage`).src = API + data.url;
            })
            .catch(err => addLog("Upload failed: " + err));

        }
    }
});
// Handle keybind selection
keybindsEl.addEventListener('click', (event) => {
    const keyDiv = event.target.closest('.keybindTemplate');
    if (!keyDiv || keyDiv.id === 'moreKeybind') return;
    const id = parseInt(keyDiv.id.substring(1));
    selected = id;
    selectedEl.textContent = `#${id}`;
    // Highlight selected keybind
    document.querySelectorAll('.keybindTemplate').forEach(div => {
        div.style.border = div.id === `k${id}` ? '2px solid blue' : '1px solid #ccc';
    });
});

// Event delegation for setting keybinds
// When the set keybind button is clicked, get the input value and send to server to save
keybindsEl.addEventListener('click', (event) => {
    // Check if a set keybind button was clicked
    if (event.target.tagName === 'BUTTON' && event.target.id.startsWith('setKeybindBtn')) {
        const id = event.target.id.replace('setKeybindBtn', '');
        const inputEl = document.getElementById(`keyInput${id}`);
        const typeEl = document.getElementById(`keyType${id}`);
        const repeatEl = document.getElementById(`keyRepeat${id}`);
        const delayEl = document.getElementById(`keyDelay${id}`);
        const keybindRepeat = repeatEl.checked;
        const keybindDelay = parseInt(delayEl.value) || 0;
        const keybindType = typeEl.value;
        const keybindAction = inputEl.value;
        if (keybindAction === "" || keybindType === "") {
            alert("Please enter both keybind action and type.");
            return;
        } else if (keybindType !== "open" && keybindType !== "launch" && keybindType !== "cmd") {
            alert("Keybind type must be one of: open, launch, cmd. See documentation for details.");
            return;
        }
        if (keybindAction && keybindType) {
            // Send the keybind action to the server to save
            fetch(`${API}/api/keybinds/${id}`, {
            method: "POST",
            headers: {
                'Content-Type': 'application/json'
            },
            body: JSON.stringify({ 
                action: keybindAction, 
                type: keybindType,
                repeat: keybindRepeat,
                delay: keybindDelay
            })
            })
            .then(r => r.json())
            .then(data => {
            addLog(`Set keybind #${id} to "${keybindAction}" of type "${keybindType}"`);
            })
            .catch(err => addLog("Set keybind failed: " + err));
        }
    }
});

// Initial update of displays and keybinds
updateDisplays();
updateKeybinds();