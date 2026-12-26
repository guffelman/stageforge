import {useState} from "react";

import Icon, {COLORS} from "../controls/Icon";
import Popover from "../controls/Popover";
import {versionTitle} from "../courage";
import type {Send} from "../state/protocol";

interface Props {
  stage: string;
  room: number | null;
  layers: number[];
  shown: number | null;
  send: Send;
}

export default function Versions({stage, room, layers, shown, send}: Props) {
  const [open, setOpen] = useState(false);
  if (layers.length < 2) return null;
  const meaning = (layer: number | null) => (layer === null ? "" : versionTitle(stage, room, layer));
  const title = (layer: number | null) => (layer === null ? "Every version" : `Version ${layer}`);
  return (
    <div className="versions">
      <button className={open ? "tool-text open" : "tool-text"} onClick={() => setOpen(!open)}>
        <span>{title(shown)}</span>
        <Icon name="closed" size={9} color={COLORS.quiet} />
      </button>
      {open && (
        <Popover className="menu-items" onClose={() => setOpen(false)}>
          {[...layers, null].map((layer) => (
            <div
              key={layer ?? "all"}
              className="menu-item"
              onClick={() => {
                setOpen(false);
                send({type: "layer", layer});
              }}
            >
              <span className="menu-mark">{layer === shown ? "\u2713" : ""}</span>
              <span className="menu-name">{title(layer)}</span>
              <div className="grow" />
              <span className="quiet line-name">{meaning(layer)}</span>
            </div>
          ))}
        </Popover>
      )}
    </div>
  );
}
