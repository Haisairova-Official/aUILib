const { app, BrowserWindow, ipcMain, dialog } = require("electron");
const { opendir, stat } = require("node:fs/promises");
const path = require("node:path");
app.commandLine.appendSwitch("disable-background-networking");
app.whenReady().then(() => {
  const win = new BrowserWindow({
    width: 680, height: 560, title: "TeaGFX / Electron", autoHideMenuBar: true,
    webPreferences: {
      sandbox: true, contextIsolation: true, nodeIntegration: false,
      preload: path.join(__dirname, "preload.js")
    }
  });
  win.webContents.setWindowOpenHandler(() => ({ action: "deny" }));
  win.webContents.on("will-navigate", event => event.preventDefault());
  ipcMain.handle("choose", async () => {
    const result = await dialog.showOpenDialog(win, { properties: ["openDirectory"] });
    return result.filePaths[0];
  });
  ipcMain.handle("preview", async (event, source, output) => {
    const names = [];
    let error = 0;
    try {
      if (!(await stat(output)).isDirectory()) error = 2;
      if (!error) {
        for await (const entry of await opendir(source)) {
          names.push(entry.name);
          if (names.length === 128) break;
        }
      }
    } catch { error = 1; }
    console.log("INPUT [" + source + "] [" + output + "]");
    for (const name of names) console.log("ITEM [" + name + "]");
    console.log("DONE count=" + names.length + " error=" + error);
    return { error, names };
  });
  win.loadFile(path.join(__dirname, "index.html"));
});
app.on("window-all-closed", () => app.quit());
