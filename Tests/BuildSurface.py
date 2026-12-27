"""Author the quay material in a disposable copy using Unreal Editor 5.8.

Run with -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities
-run=pythonscript -script=<absolute path to this file>. No external images required.
An existing material is never overwritten. Build from a clean Content directory.
"""
import unreal as ue

# Three channels distinguish bare metal, paint roughness and salt exposure.
# For the wave mesh a negative third component selects the ripple calculation.
# UV-based grain stays attached to a moving container and to the travelling beam.
FINISH = r"""
struct CoastGrain
{
    float hash(float2 p)
    {
        float3 v = frac(float3(p.x, p.y, p.x) * float3(.119,.151,.117));
        v += dot(v, v.zxy + 21.9);
        return frac((v.x + v.y) * v.z);
    }
    float noise(float2 p)
    {
        float2 i = floor(p);
        float2 f = frac(p);
        f = f*f*(3.-2.*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+1.),f.x),f.y);
    }
};
CoastGrain grain;
float2 uv = PanelUV;
if (SurfaceInfo.z < 0.)
{
    float2 swell = uv * float2(146., 70.);
    float t = TideClock * .75;
    float a = grain.noise(swell + float2(t,t*.47));
    float b = grain.noise(swell * 2.7 + float2(-t*1.35,t));
    float c = grain.noise(swell * float2(5.4,2.1) - t * .64);
    float h = (a-.5)*.24 + (b-.5)*.17 + (c-.5)*.09;
    Micro = normalize(float3(h, (b-a)*.22, 1));
    Brilliance = .23 + .13 * b;
    Ferrous = .0;
    return Paint * (.9+h) + float3(.04,.06,.085) * saturate(h*3.);
}
float salt = saturate(SurfaceInfo.z);
float2 st = uv + Paint.rg + float2(.23,.71);
float bloom = grain.noise(st * 8.);
float fleck = grain.noise(st * float2(137., 98.));
float runs = grain.noise(st * float2(87., 3.));
float cut = grain.noise(float2(st.x*14., (st.y+.11*st.x)*160.));
float2 nearEdge = min(frac(uv),1.-frac(uv));
float seam = 1.-smoothstep(.0,.046,min(nearEdge.x,nearEdge.y));
float dz = .39*bloom + .42*fleck + .19*runs;
float rust = smoothstep(.685,.805,dz + seam*.186) * salt;
float chip = smoothstep(.81,.923,cut + .087*fleck) * salt;
float rib = 1. - salt*(.15*(1.-runs)+.095*(1.-bloom)+.14*(1.-fleck));
float3 oxide = lerp(float3(.038,.013,.009),float3(.37,.105,.032),runs);
float3 worn = lerp(lerp(Paint*rib, oxide, rust*.85),float3(.44,.49,.5),chip*.72);
Ferrous = saturate(lerp(SurfaceInfo.x, .95, chip) * (1.-rust));
Brilliance = clamp(SurfaceInfo.y + salt*((dz-.5)*.44 + rust*.25 - chip*.24),.135,.94);
Micro = normalize(float3((fleck-.5)*.21*salt,(runs-cut)*.1*salt,1));
return worn;
"""


def build():
    if ue.EditorAssetLibrary.does_asset_exist('/Game/Quay/M_SaltSpray'):
        raise RuntimeError("Work in a clean staging copy with no existing material.")
    material = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_SaltSpray', '/Game/Quay', ue.Material, ue.MaterialFactoryNew())
    edit = ue.MaterialEditingLibrary
    prop = ue.MaterialProperty
    types = ue.CustomMaterialOutputType
    edit.set_base_material_usage(material, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

    def node(cls, x, y, **values):
        entry = edit.create_material_expression(material, cls, x, y)
        entry.set_editor_properties(values)
        return entry

    inputs = {
        'PanelUV': node(ue.MaterialExpressionTextureCoordinate, -970, -400),
        'Paint': node(ue.MaterialExpressionVectorParameter, -970, -220,
                      parameter_name='Color', default_value=ue.LinearColor(.15, .41, .47, 1)),
        'SurfaceInfo': node(ue.MaterialExpressionVectorParameter, -970, 130,
                            parameter_name='Finish', default_value=ue.LinearColor(0, .56, .5, 1)),
        'TideClock': node(ue.MaterialExpressionScalarParameter, -970, 440,
                          parameter_name='WaterSeconds', default_value=0.0),
    }
    extra = [('Brilliance', types.CMOT_FLOAT1, prop.MP_ROUGHNESS),
             ('Ferrous', types.CMOT_FLOAT1, prop.MP_METALLIC),
             ('Micro', types.CMOT_FLOAT3, prop.MP_NORMAL)]
    pins = []
    outlets = []
    for key in inputs:
        pin = ue.CustomInput()
        pin.set_editor_property('input_name', key)
        pins.append(pin)
    for name, kind, _ in extra:
        pin = ue.CustomOutput()
        pin.set_editor_properties(dict(output_name=name, output_type=kind))
        outlets.append(pin)
    paint = node(ue.MaterialExpressionCustom, -440, 0,
                 description='Salt spray | paint, bare steel and ripples', code=FINISH,
                 output_type=types.CMOT_FLOAT3, inputs=pins, additional_outputs=outlets)
    for key, entry in inputs.items():
        if not edit.connect_material_expressions(entry, '', paint, key):
            raise RuntimeError('Cannot connect ' + key)
    for name, _, dest in [('', types.CMOT_FLOAT3, prop.MP_BASE_COLOR)] + extra:
        if not edit.connect_material_property(paint, name, dest):
            raise RuntimeError('Cannot connect output ' + name)
    edit.recompile_material(material)
    if not ue.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False):
        raise RuntimeError('Could not save M_SaltSpray')
    ue.log('Salt spray material written and saved')


build()
