import type {ReactNode} from "react";

import Icon, {COLORS, type IconName} from "./Icon";
import IconTile from "./IconTile";
import {useKeys} from "./useKeys";

interface Props {
  icon: IconName;
  color: string;
  title: string;
  note: string;
  actions: {title: string; onPick: () => void; disabled?: boolean}[];
  onClose?: () => void;
  wide?: boolean;
  children?: ReactNode;
}

export default function Dialog({icon, color, title, note, actions, onClose, wide = false, children}: Props) {
  useKeys({Enter: actions[0]?.onPick, Escape: onClose});
  return (
    <div className="cover">
      <div className={wide ? "dialog wide" : "dialog"}>
        <div className="dialog-head">
          <IconTile icon={icon} color={color} size={38} />
          <div className="dialog-about">
            <span className="dialog-title">{title}</span>
            <span className="quiet">{note}</span>
          </div>
          {onClose !== undefined && (
            <button className="tool-button" onClick={onClose}>
              <Icon name="close" size={11} color={COLORS.quiet} />
            </button>
          )}
        </div>
        {children}
        {actions.length > 0 && <div className="dialog-foot">
          {actions.map((action, index) => (
            <button key={action.title} className={index === 0 ? "action primary" : "action"} disabled={action.disabled} onClick={action.onPick}>
              {action.title}
            </button>
          ))}
        </div>}
      </div>
    </div>
  );
}
