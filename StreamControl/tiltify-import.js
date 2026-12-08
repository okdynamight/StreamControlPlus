(() => {
  const script = document.currentScript;
  const dataUrl = script?.dataset.tiltifyUrl || "./tiltify.json";
  const rendered = new WeakMap();
  let current = null;
  let pending = false;
  let lastContent = "";

  function readPath(value, path) {
    if (!path) return value;
    return path.split(".").reduce((result, key) => {
      if (result == null || !Object.prototype.hasOwnProperty.call(Object(result), key)) return undefined;
      return result[key];
    }, value);
  }

  function text(value) {
    return value == null || typeof value === "object" ? "" : String(value);
  }

  function renderFields(root, item) {
    root.querySelectorAll("[data-tiltify-field]").forEach(element => {
      element.textContent = text(readPath(item, element.dataset.tiltifyField));
    });
  }

  function renderList(container, items) {
    const template = Array.from(container.children).find(child => child.tagName === "TEMPLATE");
    if (!template) return;
    (rendered.get(container) || []).forEach(node => node.remove());
    const nodes = [];
    for (const item of Array.isArray(items) ? items : []) {
      const fragment = template.content.cloneNode(true);
      renderFields(fragment, item);
      fragment.querySelectorAll("[data-tiltify-each]").forEach(nested => {
        renderList(nested, readPath(item, nested.dataset.tiltifyEach));
      });
      nodes.push(...Array.from(fragment.childNodes));
      container.appendChild(fragment);
    }
    rendered.set(container, nodes);
  }

  function render(data) {
    document.querySelectorAll("[data-tiltify]").forEach(element => {
      element.textContent = text(readPath(data, element.dataset.tiltify));
    });
    document.querySelectorAll("[data-tiltify-list]").forEach(element => {
      renderList(element, readPath(data, element.dataset.tiltifyList));
    });
    document.querySelectorAll("[data-tiltify-entry][data-tiltify-id]").forEach(element => {
      const list = readPath(data, element.dataset.tiltifyEntry);
      const item = Array.isArray(list) ? list.find(entry => String(entry?.id) === element.dataset.tiltifyId) : null;
      renderFields(element, item);
      element.querySelectorAll("[data-tiltify-each]").forEach(nested => {
        renderList(nested, readPath(item, nested.dataset.tiltifyEach));
      });
    });
  }

  async function refresh() {
    if (pending) return current;
    pending = true;
    try {
      const response = await fetch(dataUrl, { cache: "no-store" });
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      const data = await response.json();
      const serialized = JSON.stringify(data);
      if (serialized !== lastContent) {
        current = data;
        lastContent = serialized;
        render(data);
        window.dispatchEvent(new CustomEvent("tiltify:update", { detail: data }));
      }
      return current;
    } catch (error) {
      console.warn("Tiltify data could not be loaded:", error.message);
      return current;
    } finally {
      pending = false;
    }
  }

  window.Tiltify = {
    refresh,
    getData: () => current,
    get: path => readPath(current, path),
    getAll: type => Array.isArray(current?.[type]) ? current[type] : [],
    getById: (type, id) => (Array.isArray(current?.[type]) ? current[type] : []).find(item => String(item?.id) === String(id)) || null,
    findByName: (type, name) => (Array.isArray(current?.[type]) ? current[type] : []).filter(item => String(item?.name || "").toLowerCase() === String(name).toLowerCase())
  };

  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", refresh, { once: true });
  else refresh();
  setInterval(refresh, 2000);
})();
