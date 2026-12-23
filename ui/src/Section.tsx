import {useState, type ReactNode} from "react";

import Icon from "./Icon";

export default function Section({title, children}: {title: string; children: ReactNode}) {
  const [open, setOpen] = useState(true);

  return (
    <div className="section">
      <div className="section-head" onClick={() => setOpen(!open)}>
        <Icon name={open ? "closed" : "open"} size={10} />
        <span>{title}</span>
      </div>
      {open && <div className="section-body">{children}</div>}
    </div>
  );
}
