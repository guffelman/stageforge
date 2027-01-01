import Dialog from "../controls/Dialog";
import {COLORS} from "../controls/Icon";
import {fileTitle} from "../courage";
import type {Send} from "../state/protocol";
import {closePhoto, useLatest} from "../state/store";
import {noteOf, Sides} from "./TestPhotos";

export default function TestPhotoDialog({send}: {send: Send}) {
  const opened = useLatest("openedPhoto");
  const {tests} = useLatest("suite");
  const shown = tests.find(({number}) => number === opened?.test)?.photos[opened?.photo ?? 0];
  if (opened === null || shown === undefined) return null;
  const keep = () => {
    send({type: "keepPhoto", ...opened});
    closePhoto();
  };
  return (
    <Dialog
      icon="picture"
      color={shown.change === "" ? COLORS.arrival : COLORS.remove}
      title={fileTitle(shown.name)}
      note={noteOf(shown)}
      actions={[{title: "Close", onPick: closePhoto}, ...(shown.change === "" ? [] : [{title: "Save this one instead", onPick: keep}])]}
      onClose={closePhoto}
      wide
    >
      <Sides photo={shown} large />
    </Dialog>
  );
}
