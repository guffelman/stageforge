import {COLORS} from "../controls/Icon";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Slider from "../controls/Slider";
import Subject from "../controls/Subject";
import {HERO} from "../courage";
import type {EditorState, Send} from "../state/protocol";

const UNITS_PER_METER = 100;

type Props = EditorState["barrier"] & {send: Send};

export default function BarrierPanel({height, lowest, highest, send}: Props) {
  return (
    <div className="inspector">
      <Subject icon="barrier" color={COLORS.remove} title="Paint a barrier" />
      <Section title="Barrier">
        <span className="quiet">
          {`Drag along the ground where ${HERO} must stop. Nobody sees it in the game. End where you started to close it`}
        </span>
        <Row label="Height">
          <div className="value">
            <Slider
              share={(height - lowest) / (highest - lowest)}
              onChange={(share) => send({type: "barrierHeight", height: lowest + share * (highest - lowest)})}
            />
            <span className="amount">{`${Math.round(height / UNITS_PER_METER)} m`}</span>
          </div>
        </Row>
        <div className="actions">
          <button className="action" onClick={() => send({type: "mode", mode: "edit"})}>
            Done painting
          </button>
        </div>
      </Section>
    </div>
  );
}
