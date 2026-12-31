import type {ReactNode} from "react";

import Icon, {COLORS} from "../controls/Icon";
import type {Tab} from "../controls/panel";

interface Props<Key extends string> {
  tabs: readonly Tab<Key>[];
  active?: Key;
  onPick?: (key: Key) => void;
  onClose: () => void;
  style: {width?: number; height?: number; marginLeft?: number};
  children: ReactNode;
}

export const TAB_HEIGHT = 30;

export default function Dock<Key extends string>({tabs, active = tabs[0]?.key, onPick, onClose, style, children}: Props<Key>) {
  return (
    <div className="dock" style={style}>
      <div className="tabs">
        {tabs.map(({key, title, icon}) => (
          <div key={key} className={key === active ? "tab active" : "tab"} onClick={() => onPick?.(key)}>
            <Icon name={icon} size={13} color={key === active ? COLORS.white : COLORS.quiet} />
            <span>{title}</span>
            {key === active && (
              <div
                className="tab-close"
                onClick={(event) => {
                  event.stopPropagation();
                  onClose();
                }}
              >
                <Icon name="close" size={8} color={COLORS.quiet} />
              </div>
            )}
          </div>
        ))}
      </div>
      {children}
    </div>
  );
}
