import {useEffect, useRef, useState, type ReactNode} from "react";

interface TipText {
  text: string;
  keys?: string;
  x: number;
  y: number;
}

const DELAY = 450;
const WIDTH = 260;
const BELOW = 20;

export function useTip() {
  const [tip, setTip] = useState<TipText | null>(null);
  const timer = useRef<ReturnType<typeof setTimeout> | undefined>(undefined);
  const hide = () => {
    clearTimeout(timer.current);
    setTip(null);
  };
  useEffect(() => () => clearTimeout(timer.current), []);
  const tipProps = (text: string, keys?: string) => ({
    onPointerEnter: (event: {clientX: number; clientY: number}) => {
      const {clientX: x, clientY: y} = event;
      clearTimeout(timer.current);
      timer.current = setTimeout(() => setTip({text, keys, x, y}), DELAY);
    },
    onPointerLeave: hide,
  });
  return {tip, tipProps, hide};
}

export function Tip({tip}: {tip: TipText | null}): ReactNode {
  if (tip === null) return null;
  const left = Math.min(tip.x, window.innerWidth - WIDTH);
  return (
    <div className="tip" style={{left, top: tip.y + BELOW}}>
      <span>{tip.text}</span>
      {tip.keys !== undefined && <span className="key">{tip.keys}</span>}
    </div>
  );
}
