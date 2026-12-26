import Picker from "../../controls/Picker";
import Row from "../../controls/Row";
import Segments from "../../controls/Segments";
import ObjectLine from "../../object/ObjectLine";
import type {CastClip, CastPart, Move, Send} from "../../state/protocol";
import {useLatest} from "../../state/store";
import {clipTitle} from "../names";
import {memberFor, MOVES, needsSpot} from "./cutscenes";

const OWN_WAY = "";
const WALKING = /walk/i;
const RUNNING = /run|dash/i;
const MOVING: Partial<Record<Move, RegExp[]>> = {walk: [WALKING, RUNNING], run: [RUNNING, WALKING]};

interface Props {
  part: CastPart;
  onChange: (part: CastPart) => void;
  onSpot: (move: Move) => void;
  onRemove: () => void;
  send: Send;
}

const clipKey = ({archive, file}: CastClip) => `${archive}/${file}`;

export default function CastRow({part, onChange, onSpot, onRemove, send}: Props) {
  const {members} = useLatest("cast");
  const {move, position, clip} = part;
  const member = memberFor(members, part);
  const clips = member?.clips ?? [];
  const pickMove = (next: Move) => {
    const fitting = MOVING[next]?.flatMap((name) => clips.filter(({file}) => name.test(file))) ?? [];
    const moving = clip ?? fitting[0];
    onChange({...part, move: next, clip: moving});
    if (needsSpot(next) && position === undefined) onSpot(next);
  };
  return (
    <div className="cast">
      <Row label="Also acting">
        <ObjectLine id={member?.id ?? NaN} send={send} onRemove={onRemove} />
      </Row>
      <Row label="Does">
        <Segments options={MOVES} value={move} onPick={pickMove} />
        {needsSpot(move) && (
          <button className="link" onClick={() => onSpot(move)}>Use the middle of this view</button>
        )}
      </Row>
      {clips.length > 0 && move !== "hide" && (
        <Row label="Animation">
          <Picker
            value={clip === undefined ? "Their own" : clipTitle(clip.file)}
            chosen={clip === undefined ? OWN_WAY : clipKey(clip)}
            options={[
              {key: OWN_WAY, title: "Their own"},
              ...clips.map((one) => ({key: clipKey(one), title: clipTitle(one.file), note: one.loops ? "loops" : "once"})),
            ]}
            onPick={(key) => onChange({...part, clip: clips.find((one) => clipKey(one) === key)})}
          />
        </Row>
      )}
    </div>
  );
}
