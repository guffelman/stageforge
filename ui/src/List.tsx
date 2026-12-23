import {useState, type ReactNode} from "react";

const ROW = 22;
const OVERSCAN = 6;
const MOST_ROWS = 8;

interface Props<T> {
  items: readonly T[];
  height?: number;
  keyOf: (item: T) => string | number;
  children: (item: T) => ReactNode;
}

export default function List<T>({items, height = Math.min(items.length, MOST_ROWS) * ROW, keyOf, children}: Props<T>) {
  const [top, setTop] = useState(0);
  const first = Math.max(0, Math.floor(top / ROW) - OVERSCAN);
  const last = Math.ceil((top + height) / ROW) + OVERSCAN;

  return (
    <div className="list" style={{height}} onScroll={(event) => setTop(event.scrollTop)}>
      <div style={{height: items.length * ROW, position: "relative", flexShrink: 0}}>
        {items.slice(first, last).map((item, index) => (
          <div key={keyOf(item)} className="slot" style={{top: (first + index) * ROW}}>
            {children(item)}
          </div>
        ))}
      </div>
    </div>
  );
}
