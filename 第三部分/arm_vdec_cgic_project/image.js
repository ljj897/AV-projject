function zoomImage(img) 
{
    //img.style.transform = 'scale(5.0)';
    //var img = document.getElementById('myImage');
    /*var clickCount = 0;
    var originalWidth = img.width;
    clickCount++;

    if (clickCount === 2) {
        // 重置图片大小
        img.style.width = originalWidth + 'px';
        clickCount = 0;
    } else if (clickCount === 1) {
        // 放大图片
        img.style.width = (originalWidth * 2) + 'px';
    }*/

    var isZoomed = false;
    if (isZoomed) {
        // 还原图片
        img.style.width = '50'; // 或者其他初始宽度
        isZoomed = false;
    } else {
        // 放大图片
        img.style.width = '400'; // 或者其他目标宽度
        isZoomed = true;
    }
}


document.querySelectorAll('.zoomable-image').forEach(function(img) {
    img.addEventListener('click', function() {
      this.style.transform = 'scale(1.5)';
    });
});


document.getElementById("myImage").addEventListener("click", function() {

    var originalWidth = img.style.width;
    var clickCount = 0;

    clickCount++;
    if (clickCount === 1) {
      //message = "You clicked the button once.";
      img.style.width = originalWidth + 'px';
      clickCount = 0;
    } else {
      //message = "You clicked the button " + clickCount + " times.";
      img.style.width = (originalWidth * 2) + 'px';
    }
    document.getElementById("clickMessage").innerText = message;
  });

