import {COLORS} from "./Icon";
import type {EditorState, Send} from "./protocol";
import Row from "./Row";
import Section from "./Section";
import Slider from "./Slider";
import Subject from "./Subject";

const UNITS_PER_METER = 100;

type Props = EditorState["barrier"] & {send: Send};

export default function BarrierPanel({height, lowest, highest, send}: Props) {
  return (
    <div className="inspector">
      <Subject icon="barrier" color={COLORS.remove} title="Paint a barrier" />
      <Section title="Barrier">
        <span className="quiet">
          Drag along the ground where Link must stop. Nobody sees it in the game. End where you started to close it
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
