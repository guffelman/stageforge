import {COLORS} from "../controls/Icon";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import type {ListedObject, Send} from "../state/protocol";
import PutBack from "./PutBack";
import SelectionActions from "./SelectionActions";

interface Props {
  count: number;
  touched: ListedObject[];
  send: Send;
}

export default function WholePanel({count, touched, send}: Props) {
  const changed = touched.filter(({change}) => change === "changed").map(({id}) => id);
  return (
    <div className="inspector">
      <Subject icon="stage" color={COLORS.stage} title={`${count} pieces`} note="Move, turn, scale, copy or remove them together">
        <SelectionActions send={send} />
      </Subject>
      {changed.length > 0 && (
        <Section title="Details">
          <Row label="Changed by you"><span>{changed.length}</span></Row>
          <PutBack ids={changed} send={send} />
        </Section>
      )}
      <span className="note">To change one piece, turn on Pick one piece above the view</span>
    </div>
  );
}
