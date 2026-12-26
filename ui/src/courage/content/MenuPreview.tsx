import type {MenuPiece, ModMenu} from "../../state/protocol";

function shownValue({value}: MenuPiece) {
  if (typeof value !== "boolean") return String(value);
  return value ? "On" : "Off";
}

function Line({piece}: {piece: MenuPiece}) {
  const {kind, text, help = ""} = piece;
  if (kind === "heading") return <div className="shown-heading">{text}</div>;
  if (kind === "missions") {
    return (
      <div className="column">
        <div className="shown-heading">{text}</div>
        <div className="shown-help">The missions the player has started</div>
      </div>
    );
  }
  if (kind === "text") return <div className="shown-help">{text}</div>;
  return (
    <div className="shown-line">
      <div className="column grow">
        <span className={kind === "button" ? "shown-button" : "shown-text"}>{text}</span>
        {help !== "" && <span className="shown-help">{help}</span>}
      </div>
      {kind !== "button" && <span className="shown-value">{`‹  ${shownValue(piece)}  ›`}</span>}
    </div>
  );
}

export default function MenuPreview({title, pieces}: ModMenu) {
  return (
    <div className="shown-menu">
      <div className="shown-title">{title}</div>
      {pieces.map((piece, at) => (
        <Line key={at} piece={piece} />
      ))}
    </div>
  );
}
