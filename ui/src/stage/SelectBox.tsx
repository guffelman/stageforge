import {useLatest} from "../state/store";

export default function SelectBox({width, height}: {width: number; height: number}) {
  const {box} = useLatest("state");
  if (box === null) return null;
  const place = {left: box.left * width, top: box.top * height, width: box.width * width, height: box.height * height};
  return <div className="select-box" style={place} />;
}
