import Icon, {COLORS} from "../controls/Icon";
import type {Send} from "../state/protocol";

export default function SelectionActions({send}: {send: Send}) {
  return (
    <>
      <button className="tool-button" onClick={() => send({type: "duplicate"})}>
        <Icon name="copy" />
      </button>
      <button className="tool-button" onClick={() => send({type: "remove"})}>
        <Icon name="remove" color={COLORS.remove} />
      </button>
    </>
  );
}
