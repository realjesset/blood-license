// Comforts. Every page works without this file.
'use strict';

// Copying. The buttons are hidden in the HTML, since without this file they would do nothing.
for (const button of document.querySelectorAll('[data-copy]')) button.hidden = false;

document.addEventListener('click', async (event) => {
  const button = event.target.closest('[data-copy]');
  if (!button) return;
  const source = document.getElementById(button.dataset.copy);
  const label = button.dataset.label ?? (button.dataset.label = button.textContent);
  try {
    await navigator.clipboard.writeText('value' in source ? source.value : source.textContent);
    button.textContent = 'Copied';
  } catch {
    // The clipboard needs HTTPS. Select the text, so that Command-C does the rest.
    selectAll(source);
    button.textContent = 'Press ⌘C';
  }
  status.textContent = button.textContent;
  setTimeout(() => { button.textContent = label; status.textContent = ''; }, 2000);
});

function selectAll(element) {
  if ('select' in element) return element.select();
  getSelection().selectAllChildren(element);
}

// Says "Copied" to a screen reader.
const status = document.body.appendChild(document.createElement('p'));
status.className = 'sr-only';
status.setAttribute('role', 'status');

// A click into a license that can't be edited selects all of it.
document.addEventListener('focusin', (event) => {
  if (event.target.matches('textarea[readonly]')) event.target.select();
});

// Asking before something that can't be undone or that hurts a customer.
const confirmDialog = document.createElement('dialog');
confirmDialog.className = 'confirm';
confirmDialog.setAttribute('aria-labelledby', 'confirm-title');
confirmDialog.innerHTML = '<form method="dialog"><h2 id="confirm-title"></h2><p></p><div>' +
  '<button class="button" value="no" autofocus>Cancel</button>' +
  '<button class="button strong-danger" value="yes"></button></div></form>';
document.body.append(confirmDialog);
let asking = null;

document.addEventListener('submit', (event) => {
  const form = event.target;
  if (!form.dataset.confirm || !confirmDialog.showModal) return;
  event.preventDefault();
  asking = form;
  confirmDialog.querySelector('h2').textContent = form.dataset.confirm;
  confirmDialog.querySelector('p').textContent = form.dataset.confirmText;
  confirmDialog.querySelector('[value=yes]').textContent = form.dataset.confirmAction;
  confirmDialog.returnValue = 'no';
  confirmDialog.showModal();
});

confirmDialog.addEventListener('close', () => {
  // submit() doesn't ask again: it sends no submit event.
  if (confirmDialog.returnValue === 'yes') asking.submit();
});

confirmDialog.addEventListener('click', (event) => {
  if (event.target === confirmDialog) confirmDialog.close('no');
});

// Choosing a product or a status searches right away.
document.addEventListener('change', (event) => {
  const form = event.target.closest('form[data-autosubmit]');
  if (form && event.target.matches('select')) form.requestSubmit();
});

// Renewing: one more year from the last day, or from today if that is later.
for (const button of document.querySelectorAll('[data-add-year]')) {
  const field = document.getElementById(button.dataset.addYear);
  button.hidden = false;
  button.addEventListener('click', () => {
    const today = new Date().toISOString().slice(0, 10);
    const from = new Date((field.value > today ? field.value : today) + 'T00:00:00Z');
    from.setUTCFullYear(from.getUTCFullYear() + 1);
    field.value = from.toISOString().slice(0, 10);
    field.focus();
  });
}
