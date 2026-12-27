import {COLORS} from "../controls/Icon";
import KindDot from "../controls/KindDot";
import {KIND_NAMES, KINDS} from "../controls/kinds";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import type {ListedObject, Send} from "../state/protocol";
import KeepPrefab from "./KeepPrefab";
import SelectionActions from "./SelectionActions";

interface Props {
  objects: ListedObject[];
  send: Send;
}

export default function GroupPanel({objects, send}: Props) {
  const counts = KINDS.map((kind) => ({kind, count: objects.filter((object) => object.kind === kind).length}));
  return (
    <div className="inspector">
      <Subject icon="actor" color={COLORS.actor} title={`${objects.length} selected`} note="Move, turn and scale them together">
        <SelectionActions send={send} />
      </Subject>
      <Section title="Details">
        {counts
          .filter(({count}) => count > 0)
          .map(({kind, count}) => (
            <div key={kind} className="value">
              <KindDot kind={kind} />
              <span className="grow">{count === 1 ? KIND_NAMES[kind].one : KIND_NAMES[kind].many}</span>
              <span>{count}</span>
            </div>
          ))}
      </Section>
      {objects.every(({kind}) => kind !== "prop") && <KeepPrefab send={send} />}
    </div>
  );
}
