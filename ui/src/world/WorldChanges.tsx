import {useState} from "react";

import Empty from "../controls/Empty";
import List from "../controls/List";
import Search from "../controls/Search";
import {usePages} from "../state/pages";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";
import ChangeLine from "./ChangeLine";

const HEAD = 36;
const FOOT = 40;
const NOTE = 40;

export default function WorldChanges({height, send}: {height: number; send: Send}) {
  const [words, setWords] = useState("");
  const {added, changed, removed, lost} = useLatest("world");
  const {selectedIds} = useLatest("state");
  const rows = usePages("changes", {words}, send);
  if (added + changed + removed === 0) return <Empty icon="check" text="This world is still as it is in the game" height={height} />;
  return (
    <div className="column">
      <div className="world-tree-head">
        <Search hint={`Search ${(added + changed + removed).toLocaleString()} changes`} value={words} onChange={setWords} />
      </div>
      {lost > 0 && (
        <span className="note" style={{height: NOTE}}>
          {`${lost.toLocaleString()} of your changes are to things this version of the game no longer has. They are kept, but do nothing`}
        </span>
      )}
      <List items={rows} height={height - HEAD - FOOT - (lost > 0 ? NOTE : 0)} keyOf={({id}) => id}>
        {(row) => <ChangeLine row={row} depth={0} chosen={selectedIds.includes(row.id)} send={send} />}
      </List>
      <div className="changes-foot">
        <button className="action" onClick={() => send({type: "putAllBack"})}>Put everything back</button>
      </div>
    </div>
  );
}
