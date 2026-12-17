"""Comparison snapshots must survive a join of different CMP operands."""
from tools.recomp import config
from tools.recomp.translator import FunctionTranslator, _merge_flag_states
from tools.recomp.disasm import Operand

BASE = 0x10000

def translate_join(consumer=bytes.fromhex('0f95c0c3')):
    # test ecx,ecx; jz alternate; cmp eax,edx; jmp join; nop;
    # alternate: cmp ebx,esi; join: consumer.
    image = bytes.fromhex('85c9740539d0eb039039f3') + consumer
    config._install([config.Section('.text', BASE, len(image), 0, len(image), True)],
                              entry_point=BASE, kernel_thunk_addr=BASE,
                              origin='flag-join-test')
    db = {BASE: {'start': hex(BASE), 'end': BASE + len(image),
                 '_addr': BASE, 'size': len(image)}}
    return FunctionTranslator(image, db).translate_function(BASE, db[BASE])

def test_different_cmp_operands_join_for_setne():
    code = translate_join()
    assert 'CMP_NE(_fa, _fb)' in code, code
    assert '_flags /* setne */' not in code

def test_different_cmp_operands_join_for_cmovne():
    code = translate_join(bytes.fromhex('0f45c7c3'))
    assert 'if (CMP_NE(_fa, _fb)) eax = edi;' in code, code

def test_unknown_path_is_not_guessed():
    assert _merge_flag_states([None, ('cmp', [])]) is None

def test_mixed_operations_are_not_guessed():
    a = Operand(type='reg', reg='eax')
    b = Operand(type='reg', reg='edx')
    assert _merge_flag_states([('cmp', [a, b]), ('test', [a, b])]) is None

def translate_mixed_width_join(consumer):
    # test ecx,ecx; jz narrow; test eax,eax; jmp join; nop; narrow: test bl,bl; join: consumer.
    # FlatOut's career race loop at 0x56D0F is this shape: the je there was lifted to the
    # never-assigned _flags, the race-over gate never skipped, and every race ended after 5 s.
    image = bytes.fromhex('85c9740585c0eb039084db') + consumer
    config._install([config.Section('.text', BASE, len(image), 0, len(image), True)],
                    entry_point=BASE, kernel_thunk_addr=BASE, origin='flag-join-width-test')
    db = {BASE: {'start': hex(BASE), 'end': BASE + len(image), '_addr': BASE, 'size': len(image)}}
    return FunctionTranslator(image, db).translate_function(BASE, db[BASE])

def test_mixed_widths_join_for_zero_flag():
    code = translate_mixed_width_join(bytes.fromhex('0f94c0c3'))      # sete al
    assert 'CMP_EQ(_fa, _fb)' in code, code
    assert '_flags /* sete */' not in code

def test_mixed_widths_join_for_unsigned_and_signed_compares():
    # The snapshots are masked (_fa/_fb) and sign-extended (_fas/_fbs) at each compare's own width.
    assert 'CMP_B(_fa, _fb)' in translate_mixed_width_join(bytes.fromhex('0f92c0c3'))    # setb al
    assert 'CMP_L(_fas, _fbs)' in translate_mixed_width_join(bytes.fromhex('0f9cc0c3'))  # setl al

def test_mixed_widths_refuse_the_sign_flag():
    # SF is the top bit at the operand's own width: not answerable for both paths at once.
    code = translate_mixed_width_join(bytes.fromhex('0f98c0c3'))       # sets al
    assert '_flags /* sets */' in code, code

def test_mixed_widths_are_marked():
    wide = [Operand(type='reg', reg='eax'), Operand(type='reg', reg='edx')]
    narrow = [Operand(type='reg', reg='al'), Operand(type='reg', reg='dl')]
    kind, ops = _merge_flag_states([('cmp', wide), ('cmp', narrow)])
    assert kind == '__mixed_width_cmp' and ops == wide
