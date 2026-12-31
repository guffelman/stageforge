import {useState} from "react";

import {useKeys} from "../controls/useKeys";
import type {Choice} from "../courage";

const ROW = 22;
const MOST_ROWS = 8;
const EDGES = 2;

interface Props {
  choices: Choice[];
  left: number;
  line: {top: number; bottom: number};
  view: {top: number; bottom: number};
  onPick: (choice: Choice) => void;
  onClose: () => void;
}

export default function CodeHints({choices, left, line, view, onPick, onClose}: Props) {
  const [marked, setMarked] = useState(0);
  const at = Math.min(marked, choices.length - 1);
  const note = choices[at]?.note ?? "";
  const frame = EDGES + (choices.some((choice) => choice.note !== "") ? ROW : 0);
  const above = line.top - view.top;
  const below = view.bottom - line.bottom;
  const wanted = Math.min(MOST_ROWS, choices.length);
  const isBelow = below >= wanted * ROW + frame || below >= above;
  const rows = Math.max(1, Math.min(wanted, Math.floor(((isBelow ? below : above) - frame) / ROW)));
  const top = isBelow ? line.bottom : line.top - rows * ROW - frame;
  const first = Math.max(0, Math.min(at, at - rows + 2, choices.length - rows));
  const pick = () => {
    const choice = choices[at];
    if (choice !== undefined) onPick(choice);
  };
  useKeys({
    ArrowDown: () => setMarked((at + 1) % choices.length),
    ArrowUp: () => setMarked((at + choices.length - 1) % choices.length),
    Enter: pick,
    Tab: pick,
    Escape: onClose,
  });

  return (
    <div className="code-hints" style={{left, top}}>
      {choices.slice(first, first + rows).map((choice, index) => (
        <div
          key={choice.name}
          className={first + index === at ? "code-hint marked" : "code-hint"}
          style={{height: ROW}}
          onPointerDown={(event) => {
            event.preventDefault();
            onPick(choice);
          }}
        >
          <span className="code-hint-name">{choice.name}</span>
          <span className="code-hint-detail">{choice.detail}</span>
        </div>
      ))}
      {frame > EDGES && <div className="code-hint code-hint-note" style={{height: ROW}}>{note}</div>}
    </div>
  );
}
