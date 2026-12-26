import type {Send} from "../../state/protocol";
import {useLatest} from "../../state/store";
import {plainText} from "./cutscenes";

export default function CutscenePreview({send}: {send: Send}) {
  const {shown, zoomed} = useLatest("preview");
  if (shown === null) {
    if (!zoomed) return null;
    return (
      <div className="view-group lens">
        <span className="quiet">Lens of a cutscene</span>
        <button className="view-word" onClick={() => send({type: "usualLens"})}>Back to the usual one</button>
      </div>
    );
  }
  const {text, dark} = shown;
  return (
    <>
      {dark > 0 && <div className="preview-dark" style={{opacity: dark}} />}
      {text !== "" && <div className="preview-text">{plainText(text)}</div>}
      <div className="view-group lens">
        <button className="view-word" onClick={() => send({type: "stopPreview"})}>Stop the preview</button>
      </div>
    </>
  );
}
