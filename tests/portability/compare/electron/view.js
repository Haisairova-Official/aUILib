const inputs = document.querySelectorAll("input");
const run = document.querySelector("#run");
const progress = document.querySelector("progress");
const journal = document.querySelector("pre");
inputs.forEach(input => {
  input.nextElementSibling.onclick = async () => {
    const name = await window.bench.choose();
    if (name) input.value = name;
  };
  input.onkeydown = event => { if (event.key === "Enter") run.click(); };
});
run.onclick = async () => {
  run.disabled = true;
  progress.value = 10;
  try {
    const { names, error } = await window.bench.preview(inputs[0].value, inputs[1].value);
    journal.textContent = [...names, error ? "路径错误" : "预览完成，未写入文件"].join("\n");
    journal.scrollTop = journal.scrollHeight;
    progress.value = error ? 0 : 100;
  } finally { run.disabled = false; }
};
