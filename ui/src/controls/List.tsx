import {CrResizeObserver, type CrElement} from "@getcreact/creact";
import {useEffect, useRef, useState, type ReactNode} from "react";

import {rowsOf, type Rows} from "./rows";

const ROW = 22;
const OVERSCAN = 6;
const MOST_ROWS = 8;

interface Props<T> {
  items: readonly T[] | Rows<T>;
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
  height = Math.min("total" in items ? items.total : items.length, MOST_ROWS) * row,
  follow = false,
  shown,
  keyOf,
  children,
}: Props<T>) {
  const source = "total" in items ? items : rowsOf(items);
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
    atEnd.current = (atEnd.current && now >= top) || now + height >= (source.total - 1) * row;
    setTop(now);
  };
  const first = Math.max(0, Math.floor(top / row) - OVERSCAN);
  const last = Math.min(source.total, Math.ceil((top + height) / row) + OVERSCAN);
  useEffect(() => source.want(first, last), [first, last]);

  return (
    <div ref={list} className="list" style={{height}} onScroll={(event) => scrolled(event.scrollTop)}>
      <div ref={rows} style={{height: source.total * row, position: "relative", flexShrink: 0}}>
        {Array.from({length: Math.max(0, last - first)}, (_, index) => {
          const item = source.at(first + index);
          return item === undefined ? null : (
            <div key={keyOf(item)} className="slot" style={{top: (first + index) * row, height: row}}>
              {children(item)}
            </div>
          );
        })}
      </div>
    </div>
  );
}
