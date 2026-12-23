import type {LeaveCommand, Send} from "./protocol";
import {stageTitle} from "./names";

interface Props {
  stage: string;
  command: LeaveCommand;
  send: Send;
  onClose: () => void;
}

export default function LeaveDialog({stage, command, send, onClose}: Props) {
  const leave = (save: boolean) => {
    onClose();
    send({...command, save});
  };
  return (
    <div className="cover">
      <div className="dialog">
        <span className="strong">{`Save your changes to ${stageTitle(stage)}?`}</span>
        <span className="quiet">They are lost if you leave without saving</span>
        <div className="actions">
          <button className="action primary" onClick={() => leave(true)}>
            Save
          </button>
          <button className="action" onClick={() => leave(false)}>
            Leave without saving
          </button>
          <button className="action" onClick={onClose}>
            Stay here
          </button>
        </div>
      </div>
    </div>
  );
}
