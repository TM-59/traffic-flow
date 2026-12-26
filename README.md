# traffic-flow

Civil and traffic engineering in C11: traffic flow, open-channel hydraulics and structural loads on simple frames, each checked against theory.

Plain C11 with only `libm`. Every law, formula or theorem the code relies on is stated in the theory handbook (`docs/theory`) with a figure, the function that implements it and the test that checks it numerically.

## Status

Work in progress. The first model and the theory handbook skeleton come in M1.

## Planned models

Civil and traffic engineering: LWR traffic flow model, Car-following model, Signal timing and Webster's formula, Open-channel flow and Manning's equation, Hydraulic jump, Flood routing by the Muskingum method, Bearing capacity of shallow foundations, Earth pressure on retaining walls, Moment distribution for continuous beams.

## License

MIT, see [LICENSE](LICENSE).
