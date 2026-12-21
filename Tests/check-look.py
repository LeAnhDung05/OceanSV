"""Exercise the live look controls on a transient copy in Unreal Editor."""
import unreal

folder = '/Game/OceanMaterials/'
asset = unreal.load_asset(folder + 'DA_OceanLook')
assert asset and asset.get_class().get_name() == 'OceanLook'
probe = unreal.new_object(asset.get_class())
# Check the class defaults before touching the transient copy. A saved
# look can override either hand without changing the shipped defaults.
assert not probe.get_editor_property('left_axe')
assert not probe.get_editor_property('show_rear_hand')
for grip_name in ('Riu_Phai', 'Giao_Trai'):
    for prefix in ('CR_', 'SK_', 'Skeleton_'):
        path = '/Game/OceanRigs/' + prefix + grip_name
        assert unreal.load_asset(path), path
unreal.log('PASS OceanLook right axe and left spear default rigs')
for key in ('sunlight', 'skylight', 'mist', 'shafts', 'skin', 'breeze', 'foliage',
            'relief', 'ripples', 'breakers', 'clarity', 'spray', 'support_roll', 'support_slide'):
    original = asset.get_editor_property(key)
    probe.set_editor_property(key, .85)
    assert abs(probe.get_editor_property(key) - .85) < 1e-4
    assert asset.get_editor_property(key) == original
for key in ('left_axe', 'show_rear_hand'):
    original = asset.get_editor_property(key)
    probe.set_editor_property(key, not original)
    assert probe.get_editor_property(key) != original
    assert asset.get_editor_property(key) == original
for key in ('spear', 'axe'):
    grip = probe.get_editor_property(key)
    grip.set_editor_property('wrist', 6.)
    grip.set_editor_property('offset', unreal.Vector(2., 1., -3.))
    grip.set_editor_property('angle', unreal.Rotator(0., 8., 0.))
    probe.set_editor_property(key, grip)
    assert probe.get_editor_property(key).get_editor_property('wrist') == 6.
unreal.log('PASS OceanLook editable grips, independent offsets and art controls')
for shader, required in {
    'Water': ['ChopScale', 'FoamScale', 'SunHeight'],
    'Flow': ['SprayScale', 'WaterClarity', 'Beam'],
    'Tropics': ['SkinLight', 'BreezeScale'],
    'Leaves': ['LeafLight', 'BreezeScale'],
    'Coast': ['ReliefScale', 'Gale'],
    'Cirrus': ['SunNorth', 'SunEast', 'SunHeight', 'Beam', 'Daylight']
}.items():
    mat = unreal.load_asset(folder + 'M_' + shader + '15')
    assert mat
    names = {str(n).lower() for n in unreal.MaterialEditingLibrary.get_scalar_parameter_names(mat)}
    for name in required:
        assert name.lower() in names, (shader, name, names)
    unreal.log('PASS OceanLook ' + shader + ' ' + ', '.join(required))
