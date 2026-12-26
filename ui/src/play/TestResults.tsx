import Icon, {COLORS} from "../controls/Icon";
import {testTitle} from "../courage";
import type {TestResult} from "./tests";

export const TEST_MARKS = {
  waiting: {icon: "time", color: COLORS.quiet},
  running: {icon: "play", color: COLORS.area},
  passed: {icon: "check", color: COLORS.arrival},
  failed: {icon: "close", color: COLORS.remove},
} as const;

export default function TestResults({results, height}: {results: TestResult[]; height: number}) {
  const count = (state: TestResult["state"]) => results.filter((one) => one.state === state).length;
  return (
    <div className="test-results" style={{height}}>
      <span className="strong">{`${count("passed")} of ${results.length} passed`}</span>
      {results.map(({name, state}) => (
        <div key={name} className={`test-result ${state}`}>
          <Icon name={TEST_MARKS[state].icon} size={11} color={TEST_MARKS[state].color} />
          <span>{testTitle(name)}</span>
        </div>
      ))}
    </div>
  );
}
