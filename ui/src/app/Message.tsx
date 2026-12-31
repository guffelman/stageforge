import {useEffect} from "react";

import Icon, {COLORS} from "../controls/Icon";
import {openPanel} from "../state/layouts";
import {clearMessage, useLatest} from "../state/store";

const TIME = 5000;

export default function Message() {
  const message = useLatest("message");
  useEffect(() => {
    if (message === null || message.failed) return;
    const timer = setTimeout(clearMessage, TIME);
    return () => clearTimeout(timer);
  }, [message]);
  if (message === null) return null;
  return (
    <>
      <span className={message.failed ? "status-message failed" : "status-message"}>{message.text}</span>
      {message.hasLog && <span className="status-part status-open" onClick={() => openPanel("console")}>Show the log</span>}
      {message.failed && (
        <button className="tool-button" onClick={clearMessage}>
          <Icon name="close" size={11} color={COLORS.quiet} />
        </button>
      )}
    </>
  );
}
