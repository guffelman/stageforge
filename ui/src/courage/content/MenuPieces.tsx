import {COLORS} from "../../controls/Icon";
import OnOff from "../../controls/OnOff";
import Row from "../../controls/Row";
import Segments from "../../controls/Segments";
import StepCard, {AddStep, type StepLook, swapped} from "../../controls/StepCard";
import TextField from "../../controls/TextField";
import ValueField from "../../controls/ValueField";
import type {MenuPiece, PieceKind} from "../../state/protocol";
import {isStill, newPiece, renamed, withChoices, withNumbers} from "../modMenu";
import ActionRows from "../story/ActionRows";

const LOOKS: Record<PieceKind, StepLook> = {
  heading: {title: "Heading", add: "Heading", icon: "story", color: COLORS.light},
  text: {title: "Text", add: "Text", icon: "talk", color: COLORS.stage},
  missions: {title: "Mission list", add: "Mission list", icon: "check", color: COLORS.arrival},
  switch: {title: "Switch", add: "Switch", icon: "switch", color: COLORS.actor},
  choice: {title: "Choice", add: "Choice", icon: "filter", color: COLORS.area},
  number: {title: "Number", add: "Number", icon: "settings", color: COLORS.door},
  button: {title: "Button", add: "Button", icon: "item", color: COLORS.chest},
};

interface PieceProps {
  piece: MenuPiece;
  onChange: (piece: MenuPiece) => void;
}

const isWhole = ({least = 0, most = 0, step = 0}: MenuPiece) => least < most && step > 0;

function NumberRow({piece, onChange}: PieceProps) {
  const field = (name: "least" | "most" | "step" | "value", title: string) => (
    <Row label={title}>
      <ValueField
        value={piece[name] ?? 0}
        onChange={(value) => {
          const next = withNumbers(piece, {[name]: Number(value)});
          if (isWhole(next)) onChange(next);
        }}
      />
    </Row>
  );
  return (
    <>
      {field("least", "Smallest")}
      {field("most", "Largest")}
      {field("step", "Step")}
      {field("value", "Starts at")}
    </>
  );
}

function Fields({piece, onChange}: PieceProps) {
  const start = (value: MenuPiece["value"]) => onChange({...piece, value});
  switch (piece.kind) {
    case "switch":
      return (
        <Row label="Starts on">
          <OnOff on={piece.value === true} onChange={start} />
        </Row>
      );
    case "choice":
      return (
        <>
          <Row label="Choices">
            <TextField value={(piece.choices ?? []).join(", ")} onCommit={(text) => onChange(withChoices(piece, text))} />
          </Row>
          <Row label="Starts with">
            <Segments options={(piece.choices ?? []).map((key) => ({key, title: key}))} value={String(piece.value)} onPick={start} />
          </Row>
        </>
      );
    case "number":
      return <NumberRow piece={piece} onChange={onChange} />;
    case "button":
      return <ActionRows label="Does" action={piece.action ?? ""} value={piece.value ?? ""} onChange={(act) => onChange({...piece, ...act})} />;
    default:
      return null;
  }
}

function Piece({piece, pieces, onChange}: PieceProps & {pieces: MenuPiece[]}) {
  const {key, help = "", kind, text} = piece;
  return (
    <div className="column">
      <Row label="Text">
        <TextField value={text} onCommit={(next) => onChange(renamed(pieces, piece, next))} />
      </Row>
      {!isStill(kind) && (
        <Row label="Explains">
          <TextField value={help} onCommit={(next) => onChange({...piece, help: next.trim()})} />
        </Row>
      )}
      <Fields piece={piece} onChange={onChange} />
      {key !== undefined && (
        <Row label="In scripts">
          <TextField value={key} onCommit={(next) => onChange({...piece, key: next.trim()})} />
        </Row>
      )}
    </div>
  );
}

interface Props {
  pieces: MenuPiece[];
  onChange: (pieces: MenuPiece[]) => void;
}

export const AddPiece = ({pieces, onChange}: Props) => (
  <AddStep looks={LOOKS} onAdd={(kind) => onChange([...pieces, newPiece(pieces, kind)])} />
);

export default function MenuPieces({pieces, onChange}: Props) {
  return (
    <div className="steps">
      {pieces.map((piece, at) => (
        <StepCard
          key={at}
          look={LOOKS[piece.kind]}
          at={at}
          count={pieces.length}
          onMove={(to) => onChange(swapped(pieces, at, to))}
          onRemove={() => onChange(pieces.toSpliced(at, 1))}
        >
          <Piece piece={piece} pieces={pieces} onChange={(next) => onChange(pieces.with(at, next))} />
        </StepCard>
      ))}
    </div>
  );
}
