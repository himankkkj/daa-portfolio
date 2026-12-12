// Inside Google Sites the page sits in an iframe, where the site has its own menu.
if (window.self !== window.top) document.documentElement.classList.add("embedded");

// Copy buttons on code listings.
document.querySelectorAll("[data-copy]").forEach(b => {
  b.hidden = false;
  b.onclick = async () => {
    const code = b.closest(".code-head").nextElementSibling;
    try {
      await navigator.clipboard.writeText(code.textContent);
      b.textContent = "Copied";
    } catch {  // clipboard access is often blocked inside an iframe
      getSelection().selectAllChildren(code);
      b.textContent = "Selected, press Ctrl+C";
    }
    setTimeout(() => (b.textContent = "Copy code"), 2500);
  };
});

// Mark the section being read in the side list.
const links = new Map([...document.querySelectorAll(".toc a")].map(a => [a.hash.slice(1), a]));
if (links.size) {
  const heads = [...links.keys()].map(id => document.getElementById(id));
  const mark = () => {
    const atEnd = innerHeight + scrollY >= document.documentElement.scrollHeight - 4;
    const here = atEnd ? heads[heads.length - 1] : heads.filter(h => h.getBoundingClientRect().top < 140).pop() || heads[0];
    links.forEach((a, id) => a.classList.toggle("here", id === here.id));
  };
  addEventListener("scroll", mark, { passive: true });
  mark();
}
