import {useEffect} from "react";

export function useKeys(actions: Record<string, (() => void) | undefined>) {
  useEffect(() => {
    const pressed = (event: KeyboardEvent) => {
      const action = actions[event.key];
      if (action === undefined) return;
      event.preventDefault();
      event.stopPropagation();
      action();
    };
    window.addEventListener("keydown", pressed, true);
    return () => window.removeEventListener("keydown", pressed, true);
  });
}
