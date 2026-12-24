import type {ReactNode} from "react";

import type {IconName} from "./Icon";
import IconTile from "./IconTile";

interface Props {
  icon: IconName;
  color: string;
  title: string;
  note?: string;
  children?: ReactNode;
}

export default function Subject({icon, color, title, note = "", children}: Props) {
  return (
    <div className="subject">
      <IconTile icon={icon} color={color} />
      <div className="subject-about">
        <span className="subject-title">{title}</span>
        {note !== "" && <span className="code">{note}</span>}
      </div>
      {children}
    </div>
  );
}
