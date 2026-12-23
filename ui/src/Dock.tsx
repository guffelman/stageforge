import type {ReactNode} from "react";

interface Props<Key extends string> {
  tabs: readonly {key: Key; title: string}[];
  active?: Key;
  onPick?: (key: Key) => void;
  style: {width?: number; height?: number};
  children: ReactNode;
}

export const TAB_HEIGHT = 26;

export default function Dock<Key extends string>({tabs, active = tabs[0]?.key, onPick, style, children}: Props<Key>) {
  return (
    <div className="dock" style={style}>
      <div className="tabs">
        {tabs.map(({key, title}) => (
          <div key={key} className={key === active ? "tab active" : "tab"} onClick={() => onPick?.(key)}>
            {title}
          </div>
        ))}
      </div>
      {children}
    </div>
  );
}
