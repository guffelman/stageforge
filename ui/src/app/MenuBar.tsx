import {useState} from "react";

import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";

export default function MenuBar({send}: {send: Send}) {
  const {menus} = useLatest("menus");
  const [open, setOpen] = useState<string | null>(null);
  return (
    <div className="menu-bar">
      {open !== null && <div className="menu-shade" onClick={() => setOpen(null)} />}
      {menus.map(({title, items}) => (
        <div key={title} className="menu">
          <div
            className={title === open ? "menu-title open" : "menu-title"}
            onPointerEnter={() => open !== null && setOpen(title)}
            onClick={() => setOpen(title === open ? null : title)}
          >
            {title}
          </div>
          {title === open && (
            <div className="menu-items">
              {items.map(({title: name, command, keys, enabled, checked}, index) =>
                command === null ? (
                  <div key={index} className="menu-line" />
                ) : (
                  <div
                    key={name}
                    className={enabled ? "menu-item" : "menu-item off"}
                    onClick={() => {
                      if (!enabled) return;
                      setOpen(null);
                      send(command);
                    }}
                  >
                    <span className="menu-mark">{checked ? "\u2713" : ""}</span>
                    <span className="menu-name">{name}</span>
                    <div className="grow" />
                    <span className="quiet">{keys}</span>
                  </div>
                ),
              )}
            </div>
          )}
        </div>
      ))}
    </div>
  );
}
