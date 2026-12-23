import type {EditorState} from "./protocol";

interface Props {
  box: EditorState["box"];
  width: number;
  height: number;
}

export default function SelectBox({box, width, height}: Props) {
  if (box === null) return null;
  const place = {left: box.left * width, top: box.top * height, width: box.width * width, height: box.height * height};
  return <div className="select-box" style={place} />;
}
