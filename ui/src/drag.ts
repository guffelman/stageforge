export function followPointer(
  from: {clientX: number; clientY: number},
  onMove: (dx: number, dy: number) => void,
  onEnd?: () => void,
) {
  const {clientX, clientY} = from;
  const move = (event: PointerEvent) => onMove(event.clientX - clientX, event.clientY - clientY);
  const end = () => {
    window.removeEventListener("pointermove", move);
    window.removeEventListener("pointerup", end);
    onEnd?.();
  };
  window.addEventListener("pointermove", move);
  window.addEventListener("pointerup", end);
}
