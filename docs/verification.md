# Verification strategy

- Check price priority across levels and FIFO time priority within a level.
- Check maker-price execution and partial fills.
- Check duplicate live IDs, zero quantity, cancel success/failure and FOK precheck rejection.
- Check IOC leaves no resting remainder.
- Run `make sanitize` under AddressSanitizer and UndefinedBehaviorSanitizer.
- Run `make bench` for a synthetic workload. Record compiler, flags, CPU, workload seed and OS before comparing results.

Current tests are small directed cases. Add randomized differential testing against an independently written reference model before relying on the implementation.
