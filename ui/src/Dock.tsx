import type {ReactNode} from "react";

import Icon, {COLORS, type IconName} from "./Icon";

export interface Tab<Key> {
  key: Key;
  title: string;
  icon: IconName;
}

interface Props<Key extends string> {
  tabs: readonly Tab<Key>[];
  active?: Key;
  marked?: Key;
  onPick?: (key: Key) => void;
  style: {width?: number; height?: number};
  children: ReactNode;
}

export const TAB_HEIGHT = 30;

export default function Dock<Key extends string>({tabs, active = tabs[0]?.key, marked, onPick, style, children}: Props<Key>) {
  return (
    <div className="dock" style={style}>
      <div className="tabs">
        {tabs.map(({key, title, icon}) => (
          <div key={key} className={key === active ? "tab active" : "tab"} onClick={() => onPick?.(key)}>
            <Icon name={icon} size={13} color={key === active ? COLORS.white : COLORS.quiet} />
            <span>{title}</span>
            {key === marked && <div className="tab-dot" />}
          </div>
        ))}
      </div>
      {children}
    </div>
  );
}
