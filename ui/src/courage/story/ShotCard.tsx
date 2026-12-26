import {COLORS} from "../../controls/Icon";
import OnOff from "../../controls/OnOff";
import Row from "../../controls/Row";
import Segments from "../../controls/Segments";
import StepCard from "../../controls/StepCard";
import TextField from "../../controls/TextField";
import PickObject from "../../object/PickObject";
import type {CastPart, Move, Send, Shot} from "../../state/protocol";
import CastRow from "./CastRow";
import {isPose, MOVES, needsSpot, POSES} from "./cutscenes";
import TalkText from "./TalkText";
import TalkValue from "./TalkValue";

const FIRST_NUMBER = 0;
const USUAL_SECONDS = 3;
const USUAL_LENS = 50;

interface Props {
  shot: Shot;
  number: number;
  at: number;
  count: number;
  playing: boolean;
  onChange: (shot: Shot) => void;
  onMove: (to: number) => void;
  onRemove: () => void;
  send: Send;
}

interface AmountProps {
  value: number;
  unit: string;
  least: number;
  most: number;
  onChange: (value: number) => void;
}

function Amount({value, unit, least, most, onChange}: AmountProps) {
  return (
    <div className="value">
      <div className="talk-number">
        <TextField
          value={String(Math.round(value * 10) / 10)}
          onCommit={(text) => {
            const typed = Number(text);
            if (text.trim() !== "" && Number.isFinite(typed)) onChange(Math.min(Math.max(typed, least), most));
          }}
        />
      </div>
      <span className="quiet">{unit}</span>
    </div>
  );
}

function TurnsOn({label, kind, value, onChange}: {
  label: string;
  kind: "story" | "switch";
  value?: number;
  onChange: (value?: number) => void;
}) {
  const isSet = value !== undefined;
  return (
    <Row label={label}>
      <OnOff on={isSet} onChange={(on) => onChange(on ? FIRST_NUMBER : undefined)} />
      {isSet && <TalkValue kind={kind} value={value} onChange={onChange} />}
    </Row>
  );
}

export default function ShotCard({shot, number, at, count, playing, onChange, onMove, onRemove, send}: Props) {
  const {from, to, seconds = USUAL_SECONDS, text = "", link, fadeIn = false, fadeOut = false, cast = []} = shot;
  const move = link?.move ?? "stand";
  const change = (part: Partial<Shot>) => onChange({...shot, ...part});
  const place = {number, shot: at};
  const pickMove = (next: Move) => {
    if (needsSpot(next) && link?.position === undefined) send({type: "takeSpot", move: next, ...place});
    else change({link: {...link, move: next}});
  };
  const setCast = (next: CastPart[]) => change({cast: next.length > 0 ? next : undefined});
  const look = {title: `Shot ${at + 1}`, add: "", icon: "scene" as const, color: playing ? COLORS.arrival : COLORS.actor};
  const view = (end: "from" | "to") => (
    <>
      <button className="action small" onClick={() => send({type: "showView", end, ...place})}>Look</button>
      <button className="action small" onClick={() => send({type: "takeView", end, ...place})}>Use this view</button>
    </>
  );
  return (
    <StepCard look={look} at={at} count={count} onMove={onMove} onRemove={onRemove}>
      <div className="shot">
        <div className="shot-side">
          <Row label="Camera">
            <div className="value">{view("from")}</div>
          </Row>
          <Row label="Glides to">
            <div className="value">
              {to === undefined ? (
                <button className="action small" onClick={() => send({type: "takeView", end: "to", ...place})}>This view</button>
              ) : (
                <>
                  {view("to")}
                  <button className="link" onClick={() => change({to: undefined})}>Stay still</button>
                </>
              )}
            </div>
          </Row>
          <Row label="Lens">
            <Amount
              value={from.fov ?? USUAL_LENS}
              unit="degrees, less is closer"
              least={5}
              most={120}
              onChange={(fov) => change({from: {...from, fov}, to: to && {...to, fov}})}
            />
          </Row>
          <Row label="Lasts">
            <Amount
              value={seconds}
              unit={text === "" ? "seconds" : "seconds, or until the text is read"}
              least={0.1}
              most={120}
              onChange={(next) => change({seconds: next})}
            />
          </Row>
          <Row label="Link">
            <Segments options={MOVES} value={isPose(move) ? "stand" : move} onPick={pickMove} />
            {needsSpot(move) && (
              <button className="link" onClick={() => send({type: "takeSpot", move, ...place})}>Use the middle of this view</button>
            )}
          </Row>
          {(move === "stand" || isPose(move)) && (
            <Row label="How he stands">
              <Segments<Move> options={POSES} value={move} onPick={pickMove} />
              {move === "turn" && (
                <Amount value={link?.yaw ?? 0} unit="degrees" least={-360} most={360} onChange={(yaw) => change({link: {...link, move, yaw}})} />
              )}
            </Row>
          )}
          {cast.map((part, index) => (
            <CastRow
              key={`${part.actor} ${part.home.join(" ")}`}
              part={part}
              onChange={(next) => setCast(cast.with(index, next))}
              onSpot={(next) => send({type: "takeSpot", move: next, part: index, ...place})}
              onRemove={() => setCast(cast.toSpliced(index, 1))}
              send={send}
            />
          ))}
          <Row label="Someone else">
            <PickObject
              owner={number}
              name={`cast ${at}`}
              title="Choose who acts"
              command={({id}) => ({type: "addToCast", id, ...place})}
            />
          </Row>
        </div>
        <div className="shot-side">
          <Row label="Text">
            <TalkText text={text} onCommit={(next) => change({text: next})} />
          </Row>
          <Row label="Fades in">
            <OnOff on={fadeIn} onChange={(on) => change({fadeIn: on})} />
          </Row>
          <Row label="Fades out">
            <OnOff on={fadeOut} onChange={(on) => change({fadeOut: on})} />
          </Row>
          <TurnsOn label="Story flag on" kind="story" value={shot.flag} onChange={(flag) => change({flag})} />
          <TurnsOn label="Switch on" kind="switch" value={shot.switch} onChange={(next) => change({switch: next})} />
          <Row label="Tells scripts">
            <TextField value={shot.signal ?? ""} onCommit={(signal) => change({signal: signal.trim() || undefined})} />
          </Row>
        </div>
      </div>
    </StepCard>
  );
}
