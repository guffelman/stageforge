import {useMemo, useState} from "react";

import Empty from "../controls/Empty";
import {matcher} from "../controls/filter";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import type {PanelProps} from "../controls/panel";
import Search from "../controls/Search";
import {useLatest} from "../state/store";

export const PROPS_TAB = "props";
const SEARCH_HEIGHT = 44;

export default function PropsPanel({height, send}: PanelProps) {
  const {props} = useLatest("props");
  const [words, setWords] = useState("");
  const shown = useMemo(() => {
    const matches = matcher(words);
    return props.filter(({model}) => matches(model)).sort((a, b) => Number(b.readable) - Number(a.readable) || b.uses - a.uses);
  }, [props, words]);
  if (props.length === 0) return <Empty icon="assets" text="Open a place to see its props" height={height} />;
  return (
    <div className="column">
      <Search hint={`Search ${props.length} props of this place`} value={words} onChange={setWords} />
      <List items={shown} height={height - SEARCH_HEIGHT} keyOf={({model}) => model}>
        {({model, uses, readable, size}) => (
          <div className="line" onClick={() => send({type: "addProp", model})}>
            <Icon name="actor" size={13} color={readable ? COLORS.stage : COLORS.quiet} />
            <span className="line-name">{model}</span>
            <div className="grow" />
            {!readable && <span className="quiet">no model here</span>}
            <span className="quiet">{`${size.map((side) => side.toFixed(1)).join(" x ")} m`}</span>
            <span className="quiet">{`used ${uses}`}</span>
          </div>
        )}
      </List>
    </div>
  );
}
