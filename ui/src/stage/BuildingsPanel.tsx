import {useMemo, useState} from "react";

import Empty from "../controls/Empty";
import {matcher} from "../controls/filter";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import type {PanelProps} from "../controls/panel";
import Search from "../controls/Search";
import {useLatest} from "../state/store";

export const BUILDINGS_TAB = "buildings";
const SEARCH_HEIGHT = 44;

export default function BuildingsPanel({height, send}: PanelProps) {
  const {buildings} = useLatest("buildings");
  const {selectedIds} = useLatest("state");
  const [words, setWords] = useState("");
  const shown = useMemo(() => {
    const matches = matcher(words);
    return buildings.filter(({model}) => matches(model));
  }, [buildings, words]);
  const selected = useMemo(() => new Set(selectedIds), [selectedIds]);
  if (buildings.length === 0) return <Empty icon="stage" text="Open a place to see its buildings" height={height} />;
  return (
    <div className="column">
      <Search hint={`Search ${buildings.length} buildings and other big things`} value={words} onChange={setWords} />
      <List items={shown} height={height - SEARCH_HEIGHT} keyOf={({id}) => `${id}`}>
        {({id, model, parts, size}) => (
          <div className={selected.has(id) ? "line active" : "line"} onClick={() => send({type: "select", id, frame: true})}>
            <Icon name="stage" size={13} color={COLORS.stage} />
            <span className="line-name">{model}</span>
            <div className="grow" />
            <span className="quiet">{`${size.map((side) => side.toFixed(0)).join(" x ")} m`}</span>
            <span className="quiet">{parts === 1 ? "1 piece" : `${parts} pieces`}</span>
          </div>
        )}
      </List>
    </div>
  );
}
