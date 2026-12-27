import Row from "../controls/Row";
import type {Send} from "../state/protocol";

export default function PutBack({ids, send}: {ids: number[]; send: Send}) {
  return (
    <Row label="From the game">
      <button className="link" onClick={() => send({type: "putBack", ids})}>
        Put it back as it was
      </button>
    </Row>
  );
}
