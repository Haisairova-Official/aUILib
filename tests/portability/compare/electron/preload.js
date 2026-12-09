const { ipcRenderer, contextBridge } = require("electron");
contextBridge.exposeInMainWorld("bench", {
  choose: () => ipcRenderer.invoke("choose"),
  preview: (src, dst) => ipcRenderer.invoke("preview", src, dst)
});
