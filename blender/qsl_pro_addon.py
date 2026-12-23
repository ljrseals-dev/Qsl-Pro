bl_info = {"name": "QSL-Pro", "blender": (3, 6, 0), "version": (0, 1, 0),
           "category": "Object", "location": "3D View > Sidebar > QSL-Pro"}

import os
import subprocess
import tempfile
from array import array

import bpy


def run(mode, src, dst, scene):
    exe = bpy.path.abspath(scene.qslpro_exe)
    profile = bpy.path.abspath(scene.qslpro_profile)
    done = subprocess.run([exe, mode, src, dst, profile], capture_output=True, text=True)
    if done.returncode:
        raise RuntimeError(done.stderr.strip() or "qslpro failed")


class QSLPRO_OT_mesh(bpy.types.Operator):
    bl_idname = "qslpro.mesh"
    bl_label = "Clean active mesh (on a copy)"
    bl_options = {"REGISTER", "UNDO"}

    def execute(self, context):
        obj = context.active_object
        if not obj or obj.type != "MESH" or obj.mode != "OBJECT":
            self.report({"ERROR"}, "Select a mesh in Object Mode")
            return {"CANCELLED"}
        me = obj.data.copy()
        me.calc_loop_triangles()
        with tempfile.TemporaryDirectory() as tmp:
            src, dst = os.path.join(tmp, "in.obj"), os.path.join(tmp, "out.obj")
            with open(src, "w") as f:
                f.writelines("v %.10g %.10g %.10g\n" % tuple(v.co) for v in me.vertices)
                f.writelines("f %d %d %d\n" % tuple(i + 1 for i in t.vertices) for t in me.loop_triangles)
            try:
                run("mesh", src, dst, context.scene)
            except (OSError, RuntimeError) as e:
                bpy.data.meshes.remove(me)
                self.report({"ERROR"}, str(e))
                return {"CANCELLED"}
            with open(dst) as f:
                co = [float(x) for line in f if line.startswith("v ") for x in line.split()[1:4]]
        if me.shape_keys:
            bpy.data.meshes.remove(me)
            self.report({"ERROR"}, "Remove shape keys first")
            return {"CANCELLED"}
        me.vertices.foreach_set("co", co)
        me.update()
        copy = obj.copy()
        copy.data = me
        copy.name = obj.name + "_qslpro"
        context.collection.objects.link(copy)
        return {"FINISHED"}


class QSLPRO_OT_image(bpy.types.Operator):
    bl_idname = "qslpro.image"
    bl_label = "Develop colour image (on a copy)"

    def execute(self, context):
        img = context.scene.qslpro_image
        if not img or img.channels != 4 or img.is_float or img.colorspace_settings.name != "sRGB":
            self.report({"ERROR"}, "Pick an 8-bit sRGB RGBA colour image")
            return {"CANCELLED"}
        w, h = img.size
        px = array("f", [0.0]) * (w * h * 4)
        img.pixels.foreach_get(px)
        rgb = array("f", [0.0]) * (w * h * 3)
        for c in range(3):
            rgb[c::3] = px[c::4]
        with tempfile.TemporaryDirectory() as tmp:
            src, dst = os.path.join(tmp, "in.pfm"), os.path.join(tmp, "out.pfm")
            with open(src, "wb") as f:
                f.write(("PF\n%d %d\n-1.0\n" % (w, h)).encode())
                rgb.tofile(f)
            try:
                run("image", src, dst, context.scene)
            except (OSError, RuntimeError) as e:
                self.report({"ERROR"}, str(e))
                return {"CANCELLED"}
            with open(dst, "rb") as f:
                for _ in range(3):
                    f.readline()
                out = array("f")
                out.fromfile(f, w * h * 3)
        for c in range(3):
            px[c::4] = out[c::3]
        new = bpy.data.images.new(img.name + "_qslpro", w, h, alpha=True)
        new.pixels.foreach_set(px)
        new.pack()
        return {"FINISHED"}


class QSLPRO_PT_panel(bpy.types.Panel):
    bl_label = "QSL-Pro"
    bl_space_type = "VIEW_3D"
    bl_region_type = "UI"
    bl_category = "QSL-Pro"

    def draw(self, context):
        col = self.layout.column()
        for name in ("qslpro_exe", "qslpro_profile"):
            col.prop(context.scene, name)
        col.operator("qslpro.mesh")
        col.prop(context.scene, "qslpro_image")
        col.operator("qslpro.image")


CLASSES = (QSLPRO_OT_mesh, QSLPRO_OT_image, QSLPRO_PT_panel)


def register():
    for c in CLASSES:
        bpy.utils.register_class(c)
    bpy.types.Scene.qslpro_exe = bpy.props.StringProperty(name="qslpro program", subtype="FILE_PATH")
    bpy.types.Scene.qslpro_profile = bpy.props.StringProperty(name="Profile", subtype="FILE_PATH")
    bpy.types.Scene.qslpro_image = bpy.props.PointerProperty(name="Image", type=bpy.types.Image)


def unregister():
    for name in ("qslpro_exe", "qslpro_profile", "qslpro_image"):
        delattr(bpy.types.Scene, name)
    for c in reversed(CLASSES):
        bpy.utils.unregister_class(c)
