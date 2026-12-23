import {useMemo, useState} from "react";

import Icon from "./Icon";
import List from "./List";
import Search from "./Search";

export interface Option {
  key: string;
  title: string;
  note?: string;
}

interface Props {
  value: string;
  options: readonly Option[];
  chosen?: string;
  onPick: (key: string) => void;
}

const ROW = 22;
const MOST_ROWS = 8;
const SEARCHED = 12;

export default function Picker({value, options, chosen, onPick}: Props) {
  const [open, setOpen] = useState(false);
  const [search, setSearch] = useState("");
  const words = search.trim().toLowerCase();
  const shown = useMemo(
    () => options.filter(({key, title}) => `${key} ${title}`.toLowerCase().includes(words)),
    [options, words],
  );
  const pick = (key: string) => {
    setOpen(false);
    setSearch("");
    onPick(key);
  };

  return (
    <div className="picker">
      <div className="picked" onClick={() => setOpen(!open)}>
        <span className="line-name">{value}</span>
        <div className="grow" />
        <Icon name={open ? "closed" : "open"} size={9} />
      </div>
      {open && (
        <div className="well">
          {options.length > SEARCHED && <Search hint="Search" value={search} onChange={setSearch} />}
          <List items={shown} height={Math.min(shown.length, MOST_ROWS) * ROW} keyOf={({key}) => key}>
            {({key, title, note}) => (
              <div className={key === chosen ? "line clip chosen" : "line clip"} onClick={() => pick(key)}>
                <span className="line-name">{title}</span>
                <div className="grow" />
                {note !== undefined && <span className="quiet">{note}</span>}
              </div>
            )}
          </List>
        </div>
      )}
    </div>
  );
}
