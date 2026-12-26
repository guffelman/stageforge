import {useState, type ReactNode} from "react";

import Icon, {COLORS} from "./Icon";

export default function Section({title, count, children}: {title: string; count?: number; children: ReactNode}) {
  const [open, setOpen] = useState(true);

  return (
    <div className="section">
      <div className="section-head" onClick={() => setOpen(!open)}>
        <Icon name={open ? "closed" : "open"} size={9} color={COLORS.quiet} />
        <span>{title}</span>
        {count !== undefined && <span className="code">{count}</span>}
      </div>
      {open && <div className="section-body">{children}</div>}
    </div>
  );
}
