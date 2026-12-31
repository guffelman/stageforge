import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import PutBack from "../object/PutBack";
import SelectionActions from "../object/SelectionActions";
import {usePages} from "../state/pages";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {countOf, lookOf} from "./looks";

const MOST_SHOWN = 16;
const ROW = 22;

export default function WholeBuilding({send}: {send: Send}) {
  const {selectedIds} = useLatest("state");
  const rows = usePages("pieces", {}, send);
  const building = rows.at(0)?.building ?? "";
  const pieces = countOf(selectedIds.length, "piece");
  const isChanged = Array.from({length: rows.total}, (_, at) => rows.at(at)?.change).some((change) => change === "changed");
  return (
    <div className="inspector">
      <Subject icon="house" color={COLORS.stage} title={building === "" ? pieces : building} note={building === "" ? "Move, turn, scale, copy or remove them together" : `${pieces}, changed together`}>
        <SelectionActions send={send} />
      </Subject>
      <Section title="Pieces" count={rows.total}>
        <List items={rows} height={Math.min(rows.total, MOST_SHOWN) * ROW} keyOf={({id}) => id}>
          {({id, title, kind, change}) => {
            const {icon, color} = lookOf(kind?.icon);
            return (
              <div className="line" onClick={() => send({type: "pickPiece", id})}>
                <Icon name={icon} size={13} color={color} />
                <span className="line-name">{title}</span>
                <div className="grow" />
                {change !== "" && <span className="added">{change}</span>}
              </div>
            );
          }}
        </List>
        {isChanged && <PutBack ids={selectedIds} send={send} />}
      </Section>
      <span className="note">Click a piece in the list to change only that one</span>
    </div>
  );
}
