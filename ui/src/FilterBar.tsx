import {useState} from "react";

import type {Filter} from "./filter";
import Icon, {COLORS} from "./Icon";
import Search from "./Search";

const FILTER_HEIGHT = 36;

export function useFilterBar(choicesHeight = 86) {
  const [open, setOpen] = useState(false);
  return {open, setOpen, choicesHeight, height: FILTER_HEIGHT + (open ? choicesHeight : 0)};
}

interface Props<T> {
  hint: string;
  filter: Filter<T>;
  bar: ReturnType<typeof useFilterBar>;
}

export default function FilterBar<T>({hint, filter, bar}: Props<T>) {
  const {words, setWords, choices, on, turn, clear, active} = filter;
  const idle = bar.open ? COLORS.white : COLORS.quiet;
  return (
    <div className="column">
      <div className="filter-row">
        <div className="grow">
          <Search hint={hint} value={words} onChange={setWords} />
        </div>
        {active && (
          <button className="tool-button" onClick={clear}>
            <Icon name="close" size={11} color={COLORS.quiet} />
          </button>
        )}
        {choices.length > 0 && (
          <button className="tool-button" onClick={() => bar.setOpen(!bar.open)}>
            <Icon name="filter" size={13} color={on.size > 0 ? COLORS.path : idle} />
          </button>
        )}
      </div>
      {bar.open && (
        <div className="filter-choices" style={{height: bar.choicesHeight}}>
          {choices.map(({key, title, color, count}) => (
            <div key={key} className={on.has(key) ? "chip on" : "chip"} onClick={() => turn(key)}>
              <div className="dot" style={{background: color}} />
              <span>{title}</span>
              <span className="quiet">{count}</span>
            </div>
          ))}
        </div>
      )}
    </div>
  );
}
