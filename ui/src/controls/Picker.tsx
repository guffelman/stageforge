import {useMemo, useState} from "react";

import {matcher} from "./filter";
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
  onOpen?: () => void;
}

const SEARCHED = 12;

export default function Picker({value, options, chosen, onPick, onOpen}: Props) {
  const [open, setOpen] = useState(false);
  const [search, setSearch] = useState("");
  const shown = useMemo(() => {
    const matches = matcher(search);
    return options.filter(({key, title}) => matches(`${key} ${title}`));
  }, [options, search]);
  const pick = (key: string) => {
    setOpen(false);
    setSearch("");
    onPick(key);
  };

  const toggle = () => {
    if (!open) onOpen?.();
    setOpen(!open);
  };

  return (
    <div className="picker">
      <div className="picked" onClick={toggle}>
        <span className="line-name">{value}</span>
        <div className="grow" />
        <Icon name={open ? "closed" : "open"} size={9} />
      </div>
      {open && (
        <div className="well">
          {options.length > SEARCHED && <Search hint="Search" value={search} onChange={setSearch} />}
          <List items={shown} keyOf={({key}) => key}>
            {({key, title, note}) => (
              <div className={key === chosen ? "line clip chosen" : "line clip"} onClick={() => pick(key)}>
                <span className="picker-title">{title}</span>
                <div className="grow" />
                {note !== undefined && <span className="quiet line-name">{note}</span>}
              </div>
            )}
          </List>
        </div>
      )}
    </div>
  );
}
