import Icon, {COLORS} from "../controls/Icon";
import {objectTitle} from "../courage";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";

interface Props {
  id: number;
  send: Send;
  onRemove: () => void;
}

export default function ObjectLine({id, send, onRemove}: Props) {
  const {objects} = useLatest("scene");
  const object = objects.find((one) => one.id === id);
  return (
    <div className="value">
      {object === undefined ? (
        <span className="line-name quiet">Gone from the scene</span>
      ) : (
        <button className="link line-name" onClick={() => send({type: "select", id, frame: true})}>
          {objectTitle(object)}
        </button>
      )}
      <div className="grow" />
      <button className="tool-button" onClick={onRemove}>
        <Icon name="remove" color={COLORS.remove} />
      </button>
    </div>
  );
}
