const infoModal = document.getElementById("infoModal");
const infoModalTitle = document.getElementById("infoModalTitle");
const infoModalBody = document.getElementById("infoModalBody");
const infoModalOk = document.getElementById("infoModalOk");

if (!(infoModal instanceof HTMLDialogElement)
    || !(infoModalTitle instanceof HTMLElement)
    || !(infoModalBody instanceof HTMLElement)
    || !(infoModalOk instanceof HTMLButtonElement)) {
    throw new Error("The info modal markup is missing or invalid.");
}

infoModalOk.addEventListener("click", () => infoModal.close());

export function showInfoModal(title, body) {
    infoModalTitle.textContent = title;
    infoModalBody.textContent = body;

    if (!infoModal.open) infoModal.showModal();
}
