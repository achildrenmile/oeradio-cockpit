# Schemas v1

This directory holds the JSON Schemas of the MQTT messages, i.e. the contract between aggregator and firmware.
They are generated from the aggregator's pydantic models and are not edited by hand.
Regenerate: `uv run python -m cockpit schemas export` in the `aggregator/` directory.
The fields are explained in [`docs/mqtt-topics.md`](../../docs/mqtt-topics.md).
