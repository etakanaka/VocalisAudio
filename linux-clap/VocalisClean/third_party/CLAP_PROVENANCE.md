# CLAP source provenance

Vendored for independently reproducible Vocalis Clean builds; no network or other Vocalis plugin is required at configure time. Original copyright and licence files are retained.

- clap-juce-extensions: https://github.com/free-audio/clap-juce-extensions, revision `7adee3a1bd4684d4caa5601100e364abccff4b4d`, MIT (Paul Walker).
- CLAP SDK: https://github.com/free-audio/clap, revision `29ffcc273be7c7c651f6c9953b99e69700e2387a`, MIT; headers report 1.2.7.
- clap-helpers: https://github.com/free-audio/clap-helpers, revision `a61bcdf0ecc2c8db1e80bfe8bf9cb7e8d9fd2bbc`, MIT.

Local changes are recorded in `clap-juce-extensions-vocalis.patch`: Linux X11 floating peers, window close notification, title/hide support (transient parenting explicitly unsupported), platform-correct API advertisement, scale validation, resize hints/peer constraints, and callback-driven dispatch for hosts without CLAP timer/fd extensions. A sleeping non-audio worker requests host callbacks; JUCE event dispatch remains on the host main thread. The worker stops and joins before wrapper destruction. No LSP code or assets are incorporated.

Review the patch and hosted test results before treating it as production ready. Existing JUCE 9.0.4 is used unchanged. The original wrapper already contains JUCE 9 compatibility branches.
