import {useState} from "react";

import Icon from "./Icon";
import {versionTitle} from "./names";
import type {Send} from "./protocol";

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
      {open && <div className="menu-shade" onClick={() => setOpen(false)} />}
      <button className="tool-text" onClick={() => setOpen(!open)}>
        <span>{title(shown)}</span>
        <Icon name="closed" size={9} />
      </button>
      {open && (
        <div className="menu-items">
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
        </div>
      )}
    </div>
  );
}
