import type {ReactNode} from "react";

import Icon, {COLORS, type IconName} from "./Icon";

export default function Empty({icon, text, height, children}: {icon: IconName; text: string; height?: number; children?: ReactNode}) {
  return (
    <div className="empty-state" style={{height}}>
      <Icon name={icon} size={26} color={COLORS.faint} />
      <span>{text}</span>
      {children !== undefined && <div className="actions">{children}</div>}
    </div>
  );
}
