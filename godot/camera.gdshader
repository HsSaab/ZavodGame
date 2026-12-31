shader_type canvas_item;
render_mode unshaded;

// Координаты курсора и сетки относятся к целой позиции пикселя 0.3.
// Учитываем смещение центра текселя при дробном увеличении.
uniform vec3 camera_view = vec3(640.0, 360.0, 1.0);

void fragment() {
    ivec2 size = textureSize(TEXTURE, 0);
    vec2 pixel = floor(UV * vec2(size));
    ivec2 cell = ivec2(camera_view.xy + (pixel - vec2(size) * 0.5) / camera_view.z);
    if (all(greaterThanEqual(cell, ivec2(0))) && all(lessThan(cell, size))) {
        COLOR = texelFetch(TEXTURE, cell, 0);
    } else {
        COLOR = vec4(36.0, 32.0, 29.0, 255.0) / 255.0;
    }
}
