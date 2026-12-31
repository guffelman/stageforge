import {useState} from "react";

import Icon, {COLORS} from "../controls/Icon";
import Popover from "../controls/Popover";
import {Tip, useTip} from "../controls/Tip";
import {versionTitle} from "../courage";
import type {Send} from "../state/protocol";

const MEANING = "The game shows different things in a stage as the story goes on";

interface Props {
  stage: string;
  room: number | null;
  layers: number[];
  shown: number | null;
  send: Send;
}

export default function Versions({stage, room, layers, shown, send}: Props) {
  const [open, setOpen] = useState(false);
  const {tip, tipProps, hide} = useTip();
  if (layers.length < 2) return null;
  const meaning = (layer: number | null) => (layer === null ? "" : versionTitle(stage, room, layer));
  const title = (layer: number | null) => (layer === null ? "Every layer" : `Layer ${layer}`);
  return (
    <div className="versions">
      <button className={open ? "tool-text open" : "tool-text"} {...tipProps(MEANING)} onClick={() => {
        hide();
        setOpen(!open);
      }}>
        <span>{title(shown)}</span>
        <Icon name="closed" size={9} color={COLORS.quiet} />
      </button>
      <Tip tip={tip} />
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
