import {useLatest} from "../state/store";

export default function ViewThings() {
  const {things} = useLatest("viewThings");
  return (
    <>
      {things.map((thing, index) => (
        <span key={index} className="view-thing" style={{left: thing.left, top: thing.top}}>
          Model unknown
        </span>
      ))}
    </>
  );
}
