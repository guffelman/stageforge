import Empty from "../controls/Empty";
import {useFilter} from "../controls/filter";
import FilterBar, {useFilterBar} from "../controls/FilterBar";
import Icon, {COLORS, type IconName} from "../controls/Icon";
import type {PanelProps} from "../controls/panel";
import {GUIDE_PAGES} from "../courage";
import type {Shortcut} from "../state/protocol";
import {useGoTo, useLatest, usePlace} from "../state/store";

interface Page {
  title: string;
  icon: IconName;
  place?: string;
  text: string;
  steps: string[];
}

export const GUIDE = "guide";
const KEYS: Page = {title: "Keys", icon: "settings", text: "", steps: []};
const PAGES: Page[] = [...(GUIDE_PAGES as Page[]), KEYS];
const LIST_WIDTH = 240;
const NO_CHOICES: never[] = [];

const pagePlace = ({title}: Page) => `${GUIDE}/${title}`;
const textOf = ({title, text, steps}: Page) => [title, text, ...steps].join(" ");

function Keys({shortcuts}: {shortcuts: Shortcut[]}) {
  return (
    <div className="guide-keys">
      {shortcuts.map(({title, keys}) => (
        <div key={title} className="guide-key">
          <span className="key">{keys}</span>
          <span>{title}</span>
        </div>
      ))}
    </div>
  );
}

export default function GuidePanel({height}: PanelProps) {
  const {shortcuts} = useLatest("shortcuts");
  const place = usePlace("guide");
  const goTo = useGoTo();
  const bar = useFilterBar();
  const filter = useFilter(PAGES, NO_CHOICES, textOf);
  const page = filter.shown.find((one) => pagePlace(one) === place) ?? filter.shown[0];
  return (
    <div className="settings" style={{height}}>
      <div className="column" style={{width: LIST_WIDTH}}>
        <FilterBar hint="Search the guide" filter={filter} bar={bar} />
        <div className="guide-pages" style={{height: height - bar.height}}>
          {filter.shown.map((one) => (
            <div key={one.title} className={one === page ? "page on" : "page"} onClick={() => goTo(pagePlace(one))}>
              <Icon name={one.icon} size={13} color={COLORS.path} />
              <span className="line-name">{one.title}</span>
            </div>
          ))}
        </div>
      </div>
      {page === undefined ? (
        <Empty icon="search" text="Nothing in the guide matches" height={height} />
      ) : (
        <div className="guide-page">
          <div className="guide-head">
            <span className="guide-title">{page.title}</span>
            {page.place !== undefined && (
              <button className="action" onClick={() => goTo(page.place ?? GUIDE)}>
                <Icon name="open" size={12} />
                <span>Take me there</span>
              </button>
            )}
          </div>
          {page.text !== "" && <span className="quiet">{page.text}</span>}
          {page.steps.map((step, at) => (
            <div key={step} className="guide-step">
              <span className="key">{String(at + 1)}</span>
              <span>{step}</span>
            </div>
          ))}
          {page === KEYS && <Keys shortcuts={shortcuts} />}
        </div>
      )}
    </div>
  );
}
