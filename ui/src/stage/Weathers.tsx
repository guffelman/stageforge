import {useState} from "react";

import Icon, {COLORS} from "../controls/Icon";
import Popover from "../controls/Popover";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";

export default function Weathers({send}: {send: Send}) {
  const {weather, weathers} = useLatest("state");
  const [open, setOpen] = useState(false);
  if (weathers.length < 2) return null;
  const pick = (index: number) => {
    setOpen(false);
    send({type: "weather", weather: index});
  };
  return (
    <div className="versions">
      <button className={open ? "tool-text open" : "tool-text"} onClick={() => setOpen(!open)}>
        <span>{weathers[weather]}</span>
        <Icon name="closed" size={9} color={COLORS.quiet} />
      </button>
      {open && (
        <Popover className="menu-items" onClose={() => setOpen(false)}>
          {weathers.map((name, index) => (
            <div key={name} className="menu-item" onClick={() => pick(index)}>
              <span className="menu-mark">{index === weather ? "\u2713" : ""}</span>
              <span className="menu-name">{name}</span>
            </div>
          ))}
        </Popover>
      )}
    </div>
  );
}
