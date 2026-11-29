# 0002 – Aggregator in Python

- **Status:** Accepted
- **Date:** 2026-11-27

## Context
The aggregator fetches heterogeneous sources (XML, REST, Telnet, MQTT, RSS) and publishes normalised JSON. The candidates were .NET and Python.

## Decision
Python 3.12 with asyncio, `aiomqtt`, `httpx`, `pydantic` v2, `uv`, `ruff`, `pytest`. The JSON Schemas for the firmware are generated from the pydantic models.

## Alternatives
- .NET: familiar and robust, but the ham radio ecosystem (cluster parsers, feeds, examples) is mostly Python, and the community can contribute more easily.

## Consequences
- Very low barrier to entry for community contributions
- Ensure type discipline with `mypy --strict` and pydantic
