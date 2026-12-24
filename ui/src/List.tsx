import {CrResizeObserver, type CrElement} from "@getcreact/creact";
import {useEffect, useRef, useState, type ReactNode} from "react";

const ROW = 22;
const OVERSCAN = 6;
const MOST_ROWS = 8;

interface Props<T> {
  items: readonly T[];
  height?: number;
  row?: number;
  follow?: boolean;
  shown?: number;
  keyOf: (item: T) => string | number;
  children: (item: T) => ReactNode;
}

export default function List<T>({
  items,
  row = ROW,
  height = Math.min(items.length, MOST_ROWS) * row,
  follow = false,
  shown,
  keyOf,
  children,
}: Props<T>) {
  const [top, setTop] = useState(0);
  const list = useRef<CrElement>(null);
  const rows = useRef<CrElement>(null);
  const atEnd = useRef(true);
  useEffect(() => {
    if (!follow || rows.current === null) return;
    const laidOut = new CrResizeObserver(() => {
      if (atEnd.current && list.current !== null) list.current.scrollTop = list.current.scrollHeight;
    });
    laidOut.observe(rows.current);
    return () => laidOut.disconnect();
  }, [follow]);
  useEffect(() => {
    if (shown === undefined || list.current === null) return;
    const place = shown * row;
    if (place < top || place + row > top + height) list.current.scrollTop = Math.max(0, place - height / 2);
  }, [shown]);
  const scrolled = (now: number) => {
    atEnd.current = (atEnd.current && now >= top) || now + height >= (items.length - 1) * row;
    setTop(now);
  };
  const first = Math.max(0, Math.floor(top / row) - OVERSCAN);
  const last = Math.ceil((top + height) / row) + OVERSCAN;

  return (
    <div ref={list} className="list" style={{height}} onScroll={(event) => scrolled(event.scrollTop)}>
      <div ref={rows} style={{height: items.length * row, position: "relative", flexShrink: 0}}>
        {items.slice(first, last).map((item, index) => (
          <div key={keyOf(item)} className="slot" style={{top: (first + index) * row, height: row}}>
            {children(item)}
          </div>
        ))}
      </div>
    </div>
  );
}
