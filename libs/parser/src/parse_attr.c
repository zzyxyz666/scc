/*
ISO/IEC 9899:2024 (en) — N3220 working draft

(6.7.13.2) attribute-specifier-sequence:
    attribute-specifier-sequence(opt) attribute-specifier
(6.7.13.2) attribute-specifier:
    [ [ attribute-list ] ]
(6.7.13.2) attribute-list:
    attribute(opt)
    attribute-list , attribute(opt)
(6.7.13.2) attribute:
    attribute-token attribute-argument-clause(opt)
(6.7.13.2) attribute-token:
    standard-attribute
    attribute-prefixed-token
(6.7.13.2) standard-attribute:
    identifier
(6.7.13.2) attribute-prefixed-token:
    attribute-prefix :: identifier
(6.7.13.2) attribute-prefix:
    identifier
(6.7.13.2) attribute-argument-clause:
    ( balanced-token-sequence(opt) )
(6.7.13.2) balanced-token-sequence:
    balanced-token
    balanced-token-sequence balanced-token
(6.7.13.2) balanced-token:
    ( balanced-token-sequence(opt) )
    [ balanced-token-sequence(opt) ]
    { balanced-token-sequence(opt) }
    any token other than a parenthesis, a bracket, or a brace
*/
