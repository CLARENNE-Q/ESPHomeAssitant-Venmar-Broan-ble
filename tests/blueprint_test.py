"""Exercise the actual blueprint guards with representative HA-shaped state.

This checks templates, not a complete Home Assistant runtime or hour-long cycle.
"""
from pathlib import Path
from types import SimpleNamespace as N

from jinja2 import Environment, StrictUndefined

from check_public import ExampleLoader
import yaml


data = yaml.load(
    (Path(__file__).resolve().parents[1] / "blueprints/presence.yaml").read_text(encoding="utf-8"),
    Loader=ExampleLoader,
)
sequence = data["actions"][1]["repeat"]["sequence"]
cancel = sequence[1]["conditions"][1]["conditions"][0]["value_template"]
ready = next(step["wait_template"] for step in sequence if "wait_template" in step)
confirm = [step["wait_template"] for step in sequence if "wait_template" in step][-1]
env = Environment(undefined=StrictUndefined)
values = {"presence_a": "off", "presence_b": "off", "link": "on", "sync": "on",
          "duration": "60.0", "result": "Retour conforme: 60 min"}
changed_at = 101


class States:
    def __call__(self, entity):
        return values.get(entity, "unknown")

    def __getitem__(self, entity):
        return N(state=values.get(entity, "unknown"), last_changed=changed_at)


context = dict(
    presence_entities=["presence_a", "presence_b"],
    expand=lambda ids: [N(state=values[e]) for e in ids if e in values],
    states=States(),
    is_state=lambda entity, wanted: values.get(entity) == wanted,
    has_value=lambda entity: values.get(entity) not in {None, "unknown", "unavailable"},
    as_timestamp=lambda value, default=0: value if isinstance(value, (int, float)) else default,
    connection_entity="link", synchronized_entity="sync", duration_entity="duration",
    command_result_entity="result", request_at=100, repeat=N(item=N(minutes=60, label="60 min")),
)


def evaluate(source):
    return env.from_string(source).render(context).strip() == "True"


assert evaluate(cancel), "All selected presence sensors off should allow cancellation"
for value in ["on", "unknown", "unavailable"]:
    values["presence_b"] = value
    assert not evaluate(cancel), f"Presence {value} must not allow cancellation"
values.pop("presence_b")
assert not evaluate(cancel), "Missing presence sensor must not allow cancellation"
values["presence_b"] = "off"
assert evaluate(ready) and evaluate(confirm)
changed_at = 99
assert not evaluate(confirm), "An old matching command result must not confirm a new request"
changed_at = 101
values["duration"] = "40"
assert not evaluate(confirm), "Wrong received duration must not confirm"
values["duration"] = "60"
values["result"] = "Demande 60 min: attente du retour"
assert not evaluate(ready) and not evaluate(confirm), "A pending command must block another request"
values["result"] = "Retour conforme: 60 min"
values["sync"] = "off"
assert not evaluate(ready) and not evaluate(confirm), "Unsynchronized state must not confirm"
values["sync"] = "on"
values["link"] = "off"
assert not evaluate(ready) and not evaluate(confirm), "Offline state must not confirm"
print("Blueprint template checks passed: absence, unknown/missing sensors, pending/offline and fresh matching state.")
