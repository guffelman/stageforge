import {fileTitle} from "../courage";
import type {SuiteTest, TestPhoto} from "../state/protocol";
import {openPhoto} from "../state/store";

export const noteOf = ({saved, change, problem}: TestPhoto) => {
  if (problem !== "") return problem;
  if (change !== "") return change;
  return saved === "" ? "The first one, later runs are compared with it" : "Like the saved one";
};

export function Sides({photo, large = false}: {photo: TestPhoto; large?: boolean}) {
  const className = large ? "photo-large" : "photo-small";
  return (
    <div className={large ? "photo-sides large" : "photo-sides"}>
      {photo.saved !== "" && (
        <div className="photo-side">
          <img className={className} src={photo.saved} />
          <span className="quiet">Saved</span>
        </div>
      )}
      <div className="photo-side">
        <img className={className} src={photo.taken} />
        <span className="quiet">This run</span>
      </div>
    </div>
  );
}

export default function TestPhotos({test}: {test: SuiteTest}) {
  return (
    <>
      {test.photos.map((photo, index) => (
        <div key={index} className="photo" onClick={() => photo.problem === "" && openPhoto({test: test.number, photo: index})}>
          <span className="strong">{fileTitle(photo.name)}</span>
          <span className={photo.change + photo.problem === "" ? "quiet" : "failure"}>
            {photo.change === "" ? noteOf(photo) : "Not like the saved one"}
          </span>
          {photo.problem === "" && <Sides photo={photo} />}
        </div>
      ))}
    </>
  );
}
