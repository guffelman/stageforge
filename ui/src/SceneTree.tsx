import {useEffect, useMemo, useState} from "react";

import Icon from "./Icon";
import KindDot from "./KindDot";
import List from "./List";
import {objectTitle} from "./names";
import type {ListedObject, Send} from "./protocol";
import Search from "./Search";
import {filterObjects, kindKey, treeRows, type Row} from "./tree";

interface Props {
  stage: string;
  objects: ListedObject[];
  selected: ListedObject | null;
  chosen: number[];
  height: number;
  send: Send;
}

const SEARCH_HEIGHT = 34;

export default function SceneTree({stage, objects, selected, chosen, height, send}: Props) {
  const [search, setSearch] = useState("");
  const [opened, setOpened] = useState<ReadonlySet<string>>(new Set());
  const rows = useMemo(
    () => treeRows(stage, filterObjects(objects, search), opened, search !== ""),
    [stage, objects, search, opened],
  );
  const marked = useMemo(() => new Set(chosen), [chosen]);
  const group = selected === null ? null : kindKey(selected.room, selected.kind);
  useEffect(() => {
    if (group !== null) setOpened((before) => (before.has(group) ? before : new Set(before).add(group)));
  }, [group]);

  const toggle = (row: Row & {type: "group"}) => {
    const key = row.depth === 0 ? `closed ${row.key}` : row.key;
    const next = new Set(opened);
    if (!next.delete(key)) next.add(key);
    setOpened(next);
  };

  return (
    <div className="column">
      <Search hint={`Search ${objects.length} objects`} value={search} onChange={setSearch} />
      <List items={rows} height={height - SEARCH_HEIGHT} keyOf={(row) => row.key}>
        {(row) => {
          if (row.type === "group") {
            return (
              <div className="line" style={{paddingLeft: 6 + row.depth * 14}} onClick={() => toggle(row)}>
                <Icon name={row.open ? "closed" : "open"} size={9} />
                <span className={row.depth === 0 ? "grow strong" : "grow"}>{row.title}</span>
                <span className="quiet">{row.count}</span>
              </div>
            );
          }
          const {id, name, exit, arrival} = row.object;
          const title = objectTitle(row.object);
          const coded = exit === null && arrival === null && title !== name;
          return (
            <div
              className={marked.has(id) ? "line chosen" : "line"}
              style={{paddingLeft: 38}}
              onClick={({shiftKey}) => send({type: "select", id, frame: true, add: shiftKey})}
            >
              <KindDot kind={row.object.kind} />
              <span className="line-name">{title}</span>
              {coded && <span className="code">{`(${name})`}</span>}
            </div>
          );
        }}
      </List>
    </div>
  );
}
